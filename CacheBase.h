#ifndef CACHE_BASE_H
#define CACHE_BASE_H

#include <string>

class CacheBase
{
protected:
    int capacity; // 용량 - 캐시 안에 넣을 수 있는 최대 데이터 수
    long long hits; // 적중 - 캐시 적중 횟수
    long long misses; // 실패 - 캐시 실패 횟수

public:
    CacheBase(int cap) : capacity(cap), hits(0), misses(0)
    {
    }

    virtual ~CacheBase() = default;

    // 캐시 조회: 있으면 value 반환, 없으면 -1 반환
    virtual int get(int key) = 0;

    // 캐시 삽입/갱신
    virtual void put(int key, int value) = 0;

    virtual std::string name() const = 0;

    double get_hit_rate() const
    {
        long long total = hits + misses;
        if (total == 0)
        {
            return 0.0;
        }
        return (static_cast<double>(hits) / total) * 100.0;
    }

    long long get_hits() const { return hits; }
    long long get_misses() const { return misses; }
};

#endif