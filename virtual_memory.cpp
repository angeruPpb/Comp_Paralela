#include <iostream>
#include <vector>
#include <queue>
#include <unordered_map>
#include <cstdlib>
#include <ctime>
#include <algorithm>
using namespace std;

class VirtualMemory {
private:
    int ramSize;                              
    int diskSize;                           
    queue<int> ramQueue;                     
    unordered_map<int, bool> inRAM;          
    vector<int> swapMemory;                  

public:
    VirtualMemory(int ram, int disk) : ramSize(ram), diskSize(disk) {}

    void accessPage(int pageId) {
        cout << "Accediendo a página " << pageId << "..." << endl;

        if (inRAM[pageId]) {
            cout << "Página " << pageId << " ya está en RAM.\n";
        } else {
            if (find(swapMemory.begin(), swapMemory.end(), pageId) != swapMemory.end()) {
                cout << "Página " << pageId << " encontrada en Memoria Virtual.\n";
                swapMemory.erase(remove(swapMemory.begin(), swapMemory.end(), pageId), swapMemory.end());
            } else 
                cout << "Page Fault: Página " << pageId << " no está en RAM.\n";

            if ((int)ramQueue.size() >= ramSize) {
                int pageOut = ramQueue.front();
                ramQueue.pop();
                inRAM[pageOut] = false;
                swapMemory.push_back(pageOut);
                cout << "Moviendo página " << pageOut << " de RAM → Memoria Virtual.\n";
                if (swapMemory.size() > diskSize) {
                    int pageRemoved = swapMemory.front();
                    swapMemory.erase(swapMemory.begin());
                    cout << "Memoria Virtual llena. Eliminando página " << pageRemoved << ".\n";
                }
            }

            ramQueue.push(pageId);
            inRAM[pageId] = true;
            cout << "Cargando página " << pageId << " en RAM.\n";
            
        }
        mostrarRAM();
        mostrarVirtual();
    }

    void mostrarRAM() {
        cout << "\tRAM actual: [ ";
        queue<int> temp = ramQueue;
        while (!temp.empty()) {
            cout << temp.front() << " ";
            temp.pop();
        }
        cout << "]\n";
    }

    void mostrarVirtual() {
        cout << "\tMemoria Virtual: [ ";
        for (int p : swapMemory) cout << p << " ";
        cout << "]\n\n";
    }
};

int main() {
    srand(time(0));

    int RAM = 4;   
    int DISK = 6; 
    VirtualMemory vm(RAM, DISK);

    for (int i = 0; i < 100; i++) {
        int page = rand() % 15;
        vm.accessPage(page);
    }

    return 0;
}
