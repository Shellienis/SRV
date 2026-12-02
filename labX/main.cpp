#include <iostream>
#include <atomic>
#include <thread>
#include <vector>
#include <cmath>
#include <chrono>
#include <windows.h>
#include <iomanip>

struct Position {
    double x;
    double y;
};

struct Node {
    Position data;
    Node* next;
    Node(Position pos) : data(pos), next(nullptr) {}
};

class LockFreeStack {
private:
    std::atomic<Node*> head;
public:
    LockFreeStack() : head(nullptr) {}

    void push(Position pos) {
        Node* newNode = new Node(pos);
        newNode->next = head.load();
        while (!head.compare_exchange_weak(newNode->next, newNode)) {
        }
    }

    bool pop(Position& result) {
        Node* oldHead = head.load();
        while (oldHead && !head.compare_exchange_weak(oldHead, oldHead->next)) {
        }
        if (oldHead) {
            result = oldHead->data;
            return true;
        }
        return false;
    }

    Node* get_head() {
        return head.load();
    }
};

double parabola(double x) {
    return -1.0 * x * (x - 4.0);
}

bool is_consistent(Node* head, double h, double epsilon) {
    if (!head) return true;

    Node* current = head;
    while (current && current->next) {
        double expected_y = parabola(current->data.x);
        if (std::abs(current->data.y - expected_y) > epsilon) {
            return false;
        }
        double diff = current->data.x - current->next->data.x;
        if (std::abs(diff - h) > epsilon) {
            return false;
        }
        current = current->next;
    }
    if (current) {
        double expected_y = parabola(current->data.x);
        if (std::abs(current->data.y - expected_y) > epsilon) {
            return false;
        }
    }
    return true;
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    LockFreeStack stack;
    std::atomic<bool> stop_flag(false);
    std::atomic<int> versions_created(0);

    const int N = 100;
    const double h = 4.0 / N;
    const double epsilon = 1e-9;
    const int READERS_COUNT = 4;

    std::vector<std::atomic<int>> readers_versions(READERS_COUNT);
    std::vector<std::atomic<int>> readers_inconsistent(READERS_COUNT);
    for (int i = 0; i < READERS_COUNT; ++i) {
        readers_versions[i] = 0;
        readers_inconsistent[i] = 0;
    }

    // Писатель (немного медленнее)
    std::thread writer([&]() {
        int i = 0;
        bool growing = true;
        while (!stop_flag) {
            if (growing) {
                if (i <= N) {
                    double x = i * h;
                    Position pos = { x, parabola(x) };
                    stack.push(pos);
                    versions_created++;
                    i++;
                }
                else {
                    growing = false;
                }
            }
            else {
                int to_remove = 1 + rand() % 3;
                for (int j = 0; j < to_remove; ++j) {
                    Position p;
                    stack.pop(p);
                }
                if (rand() % 2 == 0) {
                    growing = true;
                    i = 0;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5)); // задержка
        }
        });

    // Читатели
    std::vector<std::thread> readers;
    for (int r = 0; r < READERS_COUNT; ++r) {
        readers.emplace_back([&, r]() {
            while (!stop_flag) {
                Node* snapshot = stack.get_head();
                if (snapshot) {
                    if (is_consistent(snapshot, h, epsilon)) {
                        readers_versions[r]++;
                    }
                    else {
                        readers_inconsistent[r]++;
                    }
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
            });
    }

    std::this_thread::sleep_for(std::chrono::seconds(10));
    stop_flag = true;

    writer.join();
    for (auto& t : readers) t.join();

    std::cout << "\n=== Результаты эксперимента ===" << std::endl;
    std::cout << "Версий создано: " << versions_created << std::endl;
    for (int r = 0; r < READERS_COUNT; ++r) {
        std::cout << "Читатель " << r << ": прочитано " << readers_versions[r]
            << ", несогласованных " << readers_inconsistent[r] << std::endl;
    }

    system("pause");
    return 0;
}