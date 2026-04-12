#ifndef OP_COUNTER_HPP
#define OP_COUNTER_HPP

// ============================================================
// Macro de conteo de operaciones asintóticas.
// Compilar con -DENABLE_OP_COUNT para activar instrumentación.
// En producción, las macros se evalúan a nada (cero overhead).
// ============================================================

#ifdef ENABLE_OP_COUNT

#define OP_COUNT_DECL   unsigned long long op_count_ = 0;
#define OP_INC          (++op_count_)
#define OP_ADD(n)       (op_count_ += (n))
#define OP_GET          (op_count_)
#define OP_RESET        (op_count_ = 0)

#else

#define OP_COUNT_DECL
#define OP_INC          ((void)0)
#define OP_ADD(n)       ((void)0)
#define OP_GET          (0ULL)
#define OP_RESET        ((void)0)

#endif

#endif // OP_COUNTER_HPP
