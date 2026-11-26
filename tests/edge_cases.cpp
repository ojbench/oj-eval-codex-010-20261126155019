#include "list.hpp"
#include <cassert>

struct Item {
    int key, id;
    static int copies;
    Item() = delete;
    Item(int k, int i) : key(k), id(i) {}
    Item(const Item &x) : key(x.key), id(x.id) { ++copies; }
    Item &operator=(const Item &) = delete;
    bool operator<(const Item &x) const { return key < x.key; }
    bool operator==(const Item &x) const { return key == x.key; }
};
int Item::copies = 0;

int main() {
    sjtu::list<Item> a, b;
    for (int i = 0; i < 1000; ++i) a.push_back(Item(i % 17, i));
    auto saved = a.begin();
    const Item *address = &*saved;
    int copies = Item::copies;
    a.sort();
    int last_key = -1, last_id = -1;
    for (auto it = a.begin(); it != a.end(); ++it) {
        assert(it->key >= last_key);
        if (it->key == last_key) assert(it->id > last_id);
        last_key = it->key; last_id = it->id;
    }
    assert(&*saved == address && Item::copies == copies);
    b.push_back(Item(0, 1000));
    auto transferred = b.begin();
    copies = Item::copies;
    a.merge(b);
    assert(b.empty() && a.size() == 1001);
    a.reverse(); a.reverse();
    assert(Item::copies == copies);
    a.erase(transferred);
    a.merge(a);
    sjtu::list<Item> copy(a);
    copy = copy;
    b = copy;
    a.unique();
    assert(a.size() == 17 && b.size() == 1000);
    sjtu::list<Item>::const_iterator ci = saved;
    assert(ci == saved && saved == ci);
    bool caught = false;
    try { a.insert(b.begin(), Item(1, 1)); }
    catch (const sjtu::invalid_iterator &) { caught = true; }
    assert(caught);
    a.clear(); b.clear(); copy.clear();
    assert(a.begin() == a.end());
}
