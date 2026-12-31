// UNTESTED: wire into ISPC's PeepholePass.cpp
#include "llvm/IR/PatternMatch.h"
using namespace llvm;
using namespace llvm::PatternMatch;

// True only for trunc((zext(a) + zext(b) + 1) / 2)
static bool isRoundedAvg(Value *V, Value *&A, Value *&B) {
    Value *Wide;
    if (!match(V, m_Trunc(m_Value(Wide))))
        return false;

    auto Sum = m_c_Add(m_c_Add(m_ZExt(m_Value(A)),
                               m_ZExt(m_Value(B))),
                       m_One());

    if (!match(Wide, m_LShr(Sum, m_One())) &&
        !match(Wide, m_UDiv(Sum, m_SpecificInt(2))))
        return false;

    Type *T = V->getType();
    return A->getType() == T && B->getType() == T &&
           (T->getScalarSizeInBits() == 8 ||
            T->getScalarSizeInBits() == 16);
}
