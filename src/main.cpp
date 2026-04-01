#include <bits/stdc++.h>
using namespace std;

// Simple segregated free list using maps with coalescing.
// Addresses are offsets in [0, poolSize).

struct Allocator {
    long long poolSize = 0;
    bool initialized = false;
    // free blocks by start -> size
    map<long long, long long> free_by_start;
    // multimap: size -> start set
    map<long long, set<long long>> size_to_starts;
    // allocated blocks: start -> size
    unordered_map<long long, long long> allocated;

    void clear() {
        poolSize = 0;
        initialized = false;
        free_by_start.clear();
        size_to_starts.clear();
        allocated.clear();
    }

    void init(long long n) {
        clear();
        poolSize = max(0LL, n);
        initialized = true;
        if (poolSize > 0) {
            free_by_start[0] = poolSize;
            size_to_starts[poolSize].insert(0);
        }
    }

    void add_free_block(long long start, long long sz) {
        if (sz <= 0) return;
        free_by_start[start] = sz;
        size_to_starts[sz].insert(start);
    }

    void remove_free_block(long long start, long long sz) {
        auto it = size_to_starts.find(sz);
        if (it != size_to_starts.end()) {
            it->second.erase(start);
            if (it->second.empty()) size_to_starts.erase(it);
        }
        free_by_start.erase(start);
    }

    // Allocate a block of at least sz, return start or -1
    long long alloc(long long sz) {
        if (!initialized || sz <= 0) return -1;
        auto it = size_to_starts.lower_bound(sz);
        if (it == size_to_starts.end()) return -1;
        long long blk_sz = it->first;
        long long start = *it->second.begin();
        // remove selected free block
        remove_free_block(start, blk_sz);

        long long rem = blk_sz - sz;
        long long alloc_start = start;
        if (rem > 0) {
            long long new_free_start = start + sz;
            add_free_block(new_free_start, rem);
        }
        allocated[alloc_start] = sz;
        return alloc_start;
    }

    // Free by start address; return true if success
    bool free_addr(long long addr) {
        auto it = allocated.find(addr);
        if (it == allocated.end()) return false;
        long long sz = it->second;
        allocated.erase(it);

        // Coalesce with neighbors
        long long start = addr;
        long long end = addr + sz;

        // predecessor: last free block with start < addr
        auto itp = free_by_start.upper_bound(start);
        if (itp != free_by_start.begin()) {
            --itp;
            long long pstart = itp->first;
            long long psz = itp->second;
            if (pstart + psz == start) {
                // merge with predecessor
                remove_free_block(pstart, psz);
                start = pstart;
                sz += psz;
            }
        }
        // successor: first free block with start >= end
        auto its = free_by_start.lower_bound(end);
        if (its != free_by_start.end()) {
            long long sstart = its->first;
            long long ssz = its->second;
            if (end == sstart) {
                remove_free_block(sstart, ssz);
                sz += ssz;
                end = start + sz;
            }
        }
        add_free_block(start, sz);
        return true;
    }

    long long max_free() const {
        if (size_to_starts.empty()) return 0;
        auto it = prev(size_to_starts.end());
        return it->first;
    }
};

static bool ieq(const string &a, const string &b){
    if (a.size()!=b.size()) return false;
    for (size_t i=0;i<a.size();++i) if (tolower((unsigned char)a[i])!=tolower((unsigned char)b[i])) return false;
    return true;
}

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    Allocator alloc;
    string tok;
    // Flexible command parser; accepts textual and numeric opcodes
    // Text commands:
    //   init N
    //   alloc X | malloc X | new X
    //   free A | freeaddr A
    //   max | getmax | querymax
    // Numeric opcodes:
    //   0 N (init), 1 X (alloc), 2 A (free), 3 or 4 (max)

    while (true) {
        if (!(cin >> tok)) break;
        // Try numeric opcode
        bool is_number = !tok.empty() && (isdigit((unsigned char)tok[0]) || ((tok[0]=='-'||tok[0]=='+') && tok.size()>1 && isdigit((unsigned char)tok[1])));
        if (is_number) {
            long long op;
            try {
                op = stoll(tok);
            } catch (...) {
                continue;
            }
            if (op == 0) {
                long long n; if (!(cin >> n)) break; alloc.init(n);
            } else if (op == 1) {
                long long x; if (!(cin >> x)) break; long long a = alloc.alloc(x); cout << a << '\n';
            } else if (op == 2) {
                long long a; if (!(cin >> a)) break; alloc.free_addr(a);
            } else if (op == 3 || op == 4) {
                cout << alloc.max_free() << '\n';
            } else {
                // Unrecognized numeric token, ignore or treat as size-only alloc? ignore
            }
            continue;
        }

        if (ieq(tok, "init")) {
            long long n; if (!(cin >> n)) break; alloc.init(n);
        } else if (ieq(tok, "alloc") || ieq(tok, "malloc") || ieq(tok, "new")) {
            long long x; if (!(cin >> x)) break; long long a = alloc.alloc(x); cout << a << '\n';
        } else if (ieq(tok, "free") || ieq(tok, "freeaddr") || ieq(tok, "delete")) {
            long long a; if (!(cin >> a)) break; alloc.free_addr(a);
        } else if (ieq(tok, "max") || ieq(tok, "getmax") || ieq(tok, "querymax")) {
            cout << alloc.max_free() << '\n';
        } else {
            // Unknown token: try to interpret as size-only allocation request
            bool numeric = !tok.empty() && (isdigit((unsigned char)tok[0]) || ((tok[0]=='-'||tok[0]=='+') && tok.size()>1 && isdigit((unsigned char)tok[1])));
            if (numeric) {
                long long x; 
                try { x = stoll(tok); } catch (...) { continue; }
                long long a = alloc.alloc(x);
                cout << a << '\n';
            } else {
                // consume the rest of the line to avoid desync
                string rest; getline(cin, rest);
            }
        }
    }
    return 0;
}

