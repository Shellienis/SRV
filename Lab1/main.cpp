#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <ctime>


void warmup() {
    std::string s = "01234";
    // Здесь специально оставлен код из задания с ошибкой
    for (unsigned int i = s.size() - 1; i >= 0; i--) {
        std::cout << s[i] << std::endl;
    }
}


unsigned long long fact10() {
    unsigned long long res = 1;
    for (int i = 2; i <= 10; ++i) {
        res *= i;
    }
    return res;
}


void exercise1() {
    const int N = 10000000;
    volatile unsigned long long sink = 0; 

    clock_t start = clock();
    for (int i = 0; i < N; ++i) {
        sink += fact10();
    }
    clock_t end = clock();

    double seconds = (double)(end - start) / CLOCKS_PER_SEC;
    std::cout << "Time (clock): " << seconds << " sec" << std::endl;
}


void Func(std::string name) {
    const int N = 10000000;
    volatile unsigned long long sink = 0;
    for (int i = 0; i < N; ++i) {
        sink += fact10();
    }
}

void exercise2() {

    auto start_par = std::chrono::high_resolution_clock::now();

    std::thread thread1(Func, "t1");
    std::thread thread2(Func, "t2");
    thread1.join();
    thread2.join();

    auto end_par = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff_par = end_par - start_par;
    std::cout << "Parallel threads time: " << diff_par.count() << " sec" << std::endl;

 
    auto start_seq = std::chrono::high_resolution_clock::now();

    Func("seq1");
    Func("seq2");

    auto end_seq = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff_seq = end_seq - start_seq;
    std::cout << "Sequential time: " << diff_seq.count() << " sec" << std::endl;
}

int main() {
    warmup(); 
    //exercise1(); 
    //exercise2(); 

    system("pause");
    return 0;
}