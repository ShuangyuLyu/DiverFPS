#ifndef JFS_CORE_ASTMATH_H
#define JFS_CORE_ASTMATH_H

#include <unordered_set>
#include <z3.h>
struct Z3AstHash {
    size_t operator()(Z3_ast ast) const {
        return std::hash<void*>()((void*)ast);
    }
};

struct Z3AstEqual {
    bool operator()(Z3_ast a, Z3_ast b) const {
        return a == b;
    }
};

#endif
