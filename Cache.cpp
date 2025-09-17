#include <iostream>
#include <unordered_map>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <algorithm>

using namespace std;

struct Block {
    int value;
    bool dirty;
};

class Cache {
private:
    unordered_map<int, Block> storage; 
    vector<int> keys;                  
    int cacheSize;                     
    int latency;                    
    string name;
    Cache* nextLevel;                 

public:
    Cache(string n, int lat, Cache* next = nullptr, int size = 5)
        : name(n), latency(lat), nextLevel(next), cacheSize(size) {}

    int read(int address) {
        if (storage.find(address) != storage.end()) {
            cout << name << " READ HIT (latencia: " << latency 
                 << " ciclos), valor " << storage[address].value << "\n";

            int val = storage[address].value;

            if (nextLevel) {
                remove(address); 
            }
            return val;
        } else {
            cout << name << " READ MISS ";
            for (auto i : storage) {
                cout << "[" << i.first << ": " << i.second.value << (i.second.dirty ? " (dirty)" : "") << "] ";
            }
            cout << "\n";
            int val = 0;

            if (nextLevel) {
                val = nextLevel->read(address);
            } else {
                
                val = rand() % 1000;
                cout << "[RAM] Acceso directo (latencia: " << latency 
                     << " ciclos), valor cargado: " << val << "\n";
            }

            insert(address, val, false);
            return val;
        }
    }

    void write(int address, int value) {
        if (storage.find(address) != storage.end()) {
            cout << name << " WRITE HIT (latencia: " << latency << " ciclos)\n";
            storage[address].value = value;
            storage[address].dirty = true;
        } else {
            cout << name << " WRITE MISS ";
            for (auto i : storage) {
                cout << "[" << i.first << ": " << i.second.value << (i.second.dirty ? " (dirty)" : "") << "] ";
            }
            cout << "\n";
            int val = nextLevel ? nextLevel->read(address) : rand() % 1000;
            insert(address, val, false);

            storage[address].value = value;
            storage[address].dirty = true;
        }
    }

    void insert(int address, int value, bool dirty) {
        if ((int)storage.size() >= cacheSize) {
            int victimIndex = rand() % keys.size();
            int victimAddr = keys[victimIndex];

            Block victimBlock = storage[victimAddr];
            cout << name << " REPLACE: sacando dirección " << victimAddr << "\n";

            if (nextLevel) {
                cout << name << " MOVIENDO " << victimAddr << " hacia " 
                     << nextLevel->getName() << "\n";
                nextLevel->insert(victimAddr, victimBlock.value, victimBlock.dirty);
            }

            storage.erase(victimAddr);
            keys.erase(keys.begin() + victimIndex);
        }

        storage[address] = {value, dirty};
        keys.push_back(address);
        cout << name << " Cargando dirección " << address 
             << " con valor " << value << (dirty ? " (dirty)" : "") << "\n";
    }

    void remove(int address) {
        storage.erase(address);
        keys.erase(std::remove(keys.begin(), keys.end(), address), keys.end());
    }

    string getName() { return name; }
};

int main() {
    srand(time(0));

    Cache RAM("RAM", 200, nullptr, 1000);
    Cache L3("L3", 40, &RAM, 5);
    Cache L2("L2", 10, &L3, 5);
    Cache L1("L1", 2, &L2, 5);

    cout << "=== Simulación de Caché (Write-Back + Movimiento jerárquico) ===\n\n";

    for (int i = 0; i < 10; i++) {
        int addr = rand() % 20;
        cout << "Lectura de dirección " << addr << "\n";
        L1.read(addr);
        cout << "\n";
    }
    cout << "\n";

    for (int i = 0; i < 5; i++) {
        int addr = rand() % 40;
        cout << "Escritura de dirección " << addr << "\n";
        L1.write(addr, rand() % 1000);
        cout << "\n";
    }
    cout << "\n";


    return 0;
}
