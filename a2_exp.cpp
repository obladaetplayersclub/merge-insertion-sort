#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <chrono>
#include <string>

class ArrayGenerator {
private:
    std::vector<int> baseRnd;
    std::vector<int> baseRev;
    std::vector<int> baseAlmost;
    int maxN;
    int maxValue;
    mutable std::mt19937_64 rng;

    void generateRandomBase() {
        baseRnd.resize(maxN);
        std::uniform_int_distribution<int> dist(0, maxValue);
        for (int i = 0; i < maxN; ++i) {
            baseRnd[i] = dist(rng);
        }
    }

    void generateReversedBase() {
        baseRev = baseRnd;
        sort(baseRev.begin(), baseRev.end());
        reverse(baseRev.begin(), baseRev.end());
    }

    void generateAlmostSortedBase() {
        baseAlmost = baseRnd;
        sort(baseAlmost.begin(), baseAlmost.end());
        int swaps = std::max(1, maxN / 100); 
        std::uniform_int_distribution<int> distIndex(0, maxN - 1);
        for (int i = 0; i < swaps; i++) {
            int i1 = distIndex(rng);
            int i2 = distIndex(rng);
            if (i1 != i2) {
                std::swap(baseAlmost[i1], baseAlmost[i2]);
            }
        }
    }
public:
    ArrayGenerator(int maxN, int maxValue, uint64_t seed) : maxN(maxN), maxValue(maxValue), rng(seed) {
        generateRandomBase();
        generateReversedBase();
        generateAlmostSortedBase();
    }

    std::vector<int> getRandom(int n) const {
        return std::vector<int>(baseRnd.begin(), baseRnd.begin() + n);
    }

    std::vector<int> getReversed(int n) const {
        return std::vector<int>(baseRev.begin(), baseRev.begin() + n);
    }

    std::vector<int> getAlmostSorted(int n) const {
        return std::vector<int>(baseAlmost.begin(), baseAlmost.begin() + n);
    }
};

void insertionSortRangeInt(std::vector<int>& a, int l, int r) {
    for (int i = l + 1; i < r; i++) {
        int key = a[i];
        int j = i - 1;
        while (j >= l && a[j] > key) {
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = key;
    }
}

void mergeRangeInt(std::vector<int>& a, std::vector<int>& tmp, int l, int m, int r) {
    int i = l;
    int j = m;
    int k = l;
    while (i < m && j < r) {
        if (a[i] <= a[j]) {
            tmp[k++] = a[i++];
        } else {
            tmp[k++] = a[j++];
        }
    }
    while (i < m) {
        tmp[k++] = a[i++];
    }
    while (j < r) {
        tmp[k++] = a[j++];
    }
    for (int t = l; t < r; ++t) {
        a[t] = tmp[t];
    }
}

void mergeSortRec(std::vector<int>& a, std::vector<int>& tmp, int l, int r) {
    int len = r - l;
    if (len <= 1) return;
    int m = l + len / 2;
    mergeSortRec(a, tmp, l, m);
    mergeSortRec(a, tmp, m, r);
    mergeRangeInt(a, tmp, l, m, r);
}

void mergeSort(std::vector<int>& a) {
    if (a.empty()) return;
    std::vector<int> tmp(a.size());
    mergeSortRec(a, tmp, 0, (int)a.size());
}

void mergeInsertionSortRec(std::vector<int>& a, std::vector<int>& tmp, int l, int r, int threshold) {
    int len = r - l;
    if (len <= threshold) {
        if (len > 1) {
            insertionSortRangeInt(a, l, r);
        }
        return;
    }
    int m = l + len / 2;
    mergeInsertionSortRec(a, tmp, l, m, threshold);
    mergeInsertionSortRec(a, tmp, m, r, threshold);
    mergeRangeInt(a, tmp, l, m, r);
}

void mergeInsertionSort(std::vector<int>& a, int threshold) {
    if (a.empty()) return;
    std::vector<int> tmp(a.size());
    mergeInsertionSortRec(a, tmp, 0, (int)a.size(), threshold);
}

class SortTester {
public:
    SortTester() = default;

    long long measureMergeSort(std::vector<int>& source, int repeats) {
        long long total = 0;
        for (int i = 0; i < repeats; ++i) {
            std::vector<int> a = source;
            auto start = std::chrono::high_resolution_clock::now();
            mergeSort(a);
            auto end = std::chrono::high_resolution_clock::now();
            long long ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            total += ms;
        }
        return total / std::max(1, repeats);
    }

    long long measureMergeInsertion(std::vector<int> &source, int threshold, int repeats) {
        long long total = 0;
        for (int i = 0; i < repeats; ++i) {
            std::vector<int> a = source;
            auto start = std::chrono::high_resolution_clock::now();
            mergeInsertionSort(a, threshold);
            auto end = std::chrono::high_resolution_clock::now();
            long long ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            total += ms;
        }
        return total / std::max(1, repeats);
    }
};


int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    const int maxN = 100000;
    const int maxValue = 6000;
    const uint64_t seed = 123456789ULL;

    ArrayGenerator generator(maxN, maxValue, seed);
    SortTester tester;

    std::vector<std::string> categories = {"random", "reversed", "almost"};
    std::vector<int> thresholds = {5, 10, 15, 20, 30, 50};
    int repeats = 5;

    std::cout << "n,category,algorithm,threshold,time_ms\n";

    for (int n = 500; n <= maxN; n += 100) {
        {
            std::vector<int> arr = generator.getRandom(n);
            long long t_merge = tester.measureMergeSort(arr, repeats);
            std::cout << n << ",random,merge,0," << t_merge << "\n";
            for (int thr : thresholds) {
                long long t_hybrid = tester.measureMergeInsertion(arr, thr, repeats);
                std::cout << n << ",random,hybrid," << thr << "," << t_hybrid << "\n";
            }
        }

        {
            std::vector<int> arr = generator.getReversed(n);
            long long t_merge = tester.measureMergeSort(arr, repeats);
            std::cout << n << ",reversed,merge,0," << t_merge << "\n";
            for (int thr : thresholds) {
                long long t_hybrid = tester.measureMergeInsertion(arr, thr, repeats);
                std::cout << n << ",reversed,hybrid," << thr << "," << t_hybrid << "\n";
            }
        }

        {
            std::vector<int> arr = generator.getAlmostSorted(n);
            long long t_merge = tester.measureMergeSort(arr, repeats);
            std::cout << n << ",almost,merge,0," << t_merge << "\n";
            for (int thr : thresholds) {
                long long t_hybrid = tester.measureMergeInsertion(arr, thr, repeats);
                std::cout << n << ",almost,hybrid," << thr << "," << t_hybrid << "\n";
            }
        }
    }

}
