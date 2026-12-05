#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <iomanip>
#include <memory>

#include "Compare_SimpleLRU.h"
#include "Compare_FIFOCache.h"
#include "LRUCache.h"
#include "SLRUCache.h"

// 시나리오 A: 자주 쓰는 핵심 데이터(Hotspot)에 요청이 몰리는 일반 패턴 (80/20 법칙)
std::vector<int> generate_hotspot_workload(int total_ops, int hot_keys, int cold_keys, unsigned int seed)
{
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> prob_dist(0, 99);
    std::uniform_int_distribution<int> hot_dist(1, hot_keys);
    std::uniform_int_distribution<int> cold_dist(hot_keys + 1, hot_keys + cold_keys);

    std::vector<int> workload;
    workload.reserve(total_ops);

    for (int i = 0; i < total_ops; i++)
    {
        if (prob_dist(rng) < 80)
        {
            workload.push_back(hot_dist(rng));
        }
        else
        {
            workload.push_back(cold_dist(rng));
        }
    }
    return workload;
}

// 시나리오 B: 핵심 데이터 요청 중간중간 일회성 대량 스캔이 끼어드는 패턴 (Scan Pollution)
std::vector<int> generate_scan_workload(int total_ops, int hot_keys, int scan_burst_size, int scan_interval, unsigned int seed)
{
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> hot_dist(1, hot_keys);

    std::vector<int> workload;
    workload.reserve(total_ops);

    int scan_key = 1000000; // 일회성 스캔용 고유 키 (절대 재호출되지 않음)
    int ops_done = 0;

    while (ops_done < total_ops)
    {
        // 1) 일반 핵심 데이터 요청 구간
        for (int i = 0; i < scan_interval && ops_done < total_ops; i++)
        {
            workload.push_back(hot_dist(rng));
            ops_done++;
        }

        // 2) 일회성 대량 스캔 구간
        for (int i = 0; i < scan_burst_size && ops_done < total_ops; i++)
        {
            workload.push_back(scan_key++);
            ops_done++;
        }
    }
    return workload;
}

// 워크로드를 캐시에 실행하고 걸린 시간(ms) 반환
double run_workload(CacheBase& cache, const std::vector<int>& workload)
{
    auto start = std::chrono::high_resolution_clock::now();

    for (size_t i = 0; i < workload.size(); i++)
    {
        int key = workload[i];
        if (cache.get(key) == -1)
        {
            cache.put(key, key * 10);
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsed = end - start;
    return elapsed.count();
}

// 실험 1: 자료구조에 따른 속도 비교 (SimpleLRU vs LRUCache)
void run_speed_benchmark()
{
    std::cout << "============================================================\n";
    std::cout << "[실험 1] 자료구조별 연산 속도 비교 (SimpleLRU O(N) vs LRU O(1))\n";
    std::cout << "============================================================\n";
    std::cout << std::left << std::setw(12) << "Capacity"
              << std::setw(12) << "Requests"
              << std::setw(18) << "SimpleLRU (ms)"
              << std::setw(18) << "Hash+LRU (ms)"
              << "Speedup\n";
    std::cout << "------------------------------------------------------------\n";

    std::vector<int> capacities = {100, 500, 1000, 2000};
    int total_ops = 50000;
    int trials = 3;

    for (size_t c = 0; c < capacities.size(); c++)
    {
        int cap = capacities[c];
        std::vector<int> workload = generate_hotspot_workload(total_ops, cap, cap * 5, 42);

        double simple_sum = 0.0;
        double hash_sum = 0.0;

        for (int t = 0; t < trials; t++)
        {
            SimpleLRU simple_cache(cap);
            LRUCache hash_cache(cap);

            simple_sum += run_workload(simple_cache, workload);
            hash_sum += run_workload(hash_cache, workload);
        }

        double simple_avg = simple_sum / trials;
        double hash_avg = hash_sum / trials;
        double speedup = (hash_avg > 0.0) ? (simple_avg / hash_avg) : 0.0;

        std::cout << std::left << std::setw(12) << cap
                  << std::setw(12) << total_ops
                  << std::fixed << std::setprecision(2)
                  << std::setw(18) << simple_avg
                  << std::setw(18) << hash_avg
                  << speedup << "x\n";
    }
    std::cout << "\n";
}

// 실험 2: 캐시 교체 정책별 적중률(Hit Rate) 비교
void run_hit_rate_experiment(const std::string& title, int capacity, const std::vector<int>& workload)
{
    std::cout << "============================================================\n";
    std::cout << title << " (Capacity: " << capacity << ", Ops: " << workload.size() << ")\n";
    std::cout << "============================================================\n";
    std::cout << std::left << std::setw(25) << "Policy"
              << std::setw(12) << "Hits"
              << std::setw(12) << "Misses"
              << "Hit Rate (%)\n";
    std::cout << "------------------------------------------------------------\n";

    std::vector<std::unique_ptr<CacheBase>> caches;
    caches.push_back(std::make_unique<FIFOCache>(capacity));
    caches.push_back(std::make_unique<LRUCache>(capacity));
    caches.push_back(std::make_unique<SLRUCache>(capacity, 0.2));
    caches.push_back(std::make_unique<SLRUCache>(capacity, 0.5));
    caches.push_back(std::make_unique<SLRUCache>(capacity, 0.8));

    for (size_t i = 0; i < caches.size(); i++)
    {
        run_workload(*caches[i], workload);
        std::cout << std::left << std::setw(25) << caches[i]->name()
                  << std::setw(12) << caches[i]->get_hits()
                  << std::setw(12) << caches[i]->get_misses()
                  << std::fixed << std::setprecision(2)
                  << caches[i]->get_hit_rate() << "%\n";
    }
    std::cout << "\n";
}

// 실험 3: 스캔 크기(Scan Burst Size) 변화에 따른 적중률 비교
void run_scan_size_experiment()
{
    std::cout << "============================================================\n";
    std::cout << "[실험 3] 스캔 크기 변화에 따른 적중률 비교 (Cap: 100, Hot: 70)\n";
    std::cout << "============================================================\n";
    std::cout << std::left << std::setw(12) << "Scan Size"
              << std::setw(14) << "FIFO (%)"
              << std::setw(14) << "LRU (%)"
              << std::setw(16) << "SLRU 50% (%)"
              << "SLRU 80% (%)\n";
    std::cout << "------------------------------------------------------------\n";

    std::vector<int> scan_sizes = {50, 100, 150, 300};
    int cap = 100;
    int ops = 100000;

    for (size_t i = 0; i < scan_sizes.size(); i++)
    {
        int s = scan_sizes[i];
        std::vector<int> wl = generate_scan_workload(ops, 70, s, 300, 42);

        FIFOCache fifo(cap);
        LRUCache lru(cap);
        SLRUCache slru50(cap, 0.5);
        SLRUCache slru80(cap, 0.8);

        run_workload(fifo, wl);
        run_workload(lru, wl);
        run_workload(slru50, wl);
        run_workload(slru80, wl);

        std::cout << std::left << std::setw(12) << s
                  << std::fixed << std::setprecision(2)
                  << std::setw(14) << fifo.get_hit_rate()
                  << std::setw(14) << lru.get_hit_rate()
                  << std::setw(16) << slru50.get_hit_rate()
                  << slru80.get_hit_rate() << "\n";
    }
    std::cout << "\n";
}

// 실험 4: 핵심 데이터(Hot Keys) 개수 변화에 따른 적중률 비교
void run_hot_keys_experiment()
{
    std::cout << "============================================================\n";
    std::cout << "[실험 4] Hot 키 개수 변화에 따른 적중률 비교 (Cap: 100, Scan: 150)\n";
    std::cout << "============================================================\n";
    std::cout << std::left << std::setw(12) << "Hot Keys"
              << std::setw(14) << "FIFO (%)"
              << std::setw(14) << "LRU (%)"
              << std::setw(16) << "SLRU 50% (%)"
              << "SLRU 80% (%)\n";
    std::cout << "------------------------------------------------------------\n";

    std::vector<int> hot_counts = {50, 70, 90, 110};
    int cap = 100;
    int ops = 100000;

    for (size_t i = 0; i < hot_counts.size(); i++)
    {
        int h = hot_counts[i];
        std::vector<int> wl = generate_scan_workload(ops, h, 150, 300, 42);

        FIFOCache fifo(cap);
        LRUCache lru(cap);
        SLRUCache slru50(cap, 0.5);
        SLRUCache slru80(cap, 0.8);

        run_workload(fifo, wl);
        run_workload(lru, wl);
        run_workload(slru50, wl);
        run_workload(slru80, wl);

        std::cout << std::left << std::setw(12) << h
                  << std::fixed << std::setprecision(2)
                  << std::setw(14) << fifo.get_hit_rate()
                  << std::setw(14) << lru.get_hit_rate()
                  << std::setw(16) << slru50.get_hit_rate()
                  << slru80.get_hit_rate() << "\n";
    }
    std::cout << "\n";
}

int main()
{
    // 1. 자료구조 속도 벤치마크
    run_speed_benchmark();

    // 2. 적중률 비교 (시나리오 A: 일반 집중 패턴)
    int cap = 100;
    int ops = 100000;
    std::vector<int> workload_a = generate_hotspot_workload(ops, 80, 1000, 42);
    run_hit_rate_experiment("[실험 2-A] 일반 집중 패턴 (Hotspot 80/20)", cap, workload_a);

    // 3. 적중률 비교 (시나리오 B: 스캔 오염 패턴)
    // 핵심 데이터 70개 요청 중간마다 일회성 데이터 150개씩 스캔 발생
    std::vector<int> workload_b = generate_scan_workload(ops, 70, 150, 300, 42);
    run_hit_rate_experiment("[실험 2-B] 스캔 오염 패턴 (Scan Pollution)", cap, workload_b);

    // 4. 추가 민감도 분석 (스캔 크기 변화 / Hot 키 개수 변화)
    run_scan_size_experiment();
    run_hot_keys_experiment();
    return 0;
}