#ifndef TARGET_GAME_UI_CORE_CALLBACK_HPP
#define TARGET_GAME_UI_CORE_CALLBACK_HPP

class CBFunctorBase;

#include <string.h>

class CBFunctorBase
{
public:
    typedef void (*PFunc)();
    typedef void (CBFunctorBase::*PMemFunc)();
    class DummyInit
    {
    };
    static const unsigned int MEM_FUNC_SIZE = sizeof(PMemFunc);

public:
    operator int() const { return callee || func; }
    void* getCallee() const { return callee; }
    char* getMemFunc() const { return (char*)memFunc; }
    CBFunctorBase() : func(NULL), callee(NULL) {}
    CBFunctorBase(const void* c, PFunc f, const void* mf, unsigned long sz) : callee((void*)c)
    {
        if (c)
        {
            memcpy(memFunc, mf, sz);
            if (sz < MEM_FUNC_SIZE)
            {
                memset(memFunc + sz, 0, MEM_FUNC_SIZE - sz);
            }
        }
        else
        {
            func = f;
        }
    }

protected:
    union
    {
        PFunc func;
        char memFunc[MEM_FUNC_SIZE];
    };
    void* callee;
};

template <class P1>
class CBFunctor1 : public CBFunctorBase
{
public:
    typedef void (*Thunk)(const CBFunctorBase&, P1);

    CBFunctor1(CBFunctorBase::DummyInit* = NULL) {}
    CBFunctor1(Thunk t, const void* c, PFunc f, const void* mf, unsigned long sz)
        : CBFunctorBase(c, f, mf, sz), thunk(t)
    {
    }
    void operator()(P1 p1) const { thunk(*this, p1); }

private:
    Thunk thunk;
};

template <class P1, class RT>
class CBFunctor1wRet : public CBFunctorBase
{
public:
    typedef RT (*Thunk)(const CBFunctorBase&, P1);

    CBFunctor1wRet(CBFunctorBase::DummyInit* = NULL) {}
    CBFunctor1wRet(Thunk t, const void* c, PFunc f, const void* mf, unsigned long sz)
        : CBFunctorBase(c, f, mf, sz), thunk(t)
    {
    }
    RT operator()(P1 p1) const { return thunk(*this, p1); }

private:
    Thunk thunk;
};

template <class P1, class P2>
class CBFunctor2 : public CBFunctorBase
{
public:
    typedef void (*Thunk)(const CBFunctorBase&, P1, P2);

    CBFunctor2(CBFunctorBase::DummyInit* = NULL) {}
    CBFunctor2(Thunk t, const void* c, PFunc f, const void* mf, unsigned long sz)
        : CBFunctorBase(c, f, mf, sz), thunk(t)
    {
    }
    void operator()(P1 p1, P2 p2) const { thunk(*this, p1, p2); }

private:
    Thunk thunk;
};

class CBFunctor0 : public CBFunctorBase
{
public:
    typedef void (*Thunk)(const CBFunctorBase&);

    CBFunctor0(CBFunctorBase::DummyInit* = NULL) {}
    CBFunctor0(Thunk t, const void* c, PFunc f, const void* mf, unsigned long sz)
        : CBFunctorBase(c, f, mf, sz), thunk(t)
    {
    }
    void operator()() const { thunk(*this); }

private:
    Thunk thunk;
};

template <class Callee, class MemFunc>
class CBMemberTranslator0 : public CBFunctor0
{
public:
    CBMemberTranslator0(Callee& c, const MemFunc& m) : CBFunctor0(thunk, &c, 0, &m, sizeof(MemFunc)) {}
    static void thunk(const CBFunctorBase& ftor)
    {
        Callee* callee = (Callee*)ftor.getCallee();
        MemFunc& memFunc(*(MemFunc*)(ftor.getMemFunc()));
        (callee->*memFunc)();
    }
};

template <class Callee, class TRT, class CallType>
inline CBMemberTranslator0<Callee, TRT (CallType::*)()> makeFunctor(CBFunctor0*,
                                                                    Callee& c,
                                                                    TRT (CallType::* const& f)())
{
    typedef TRT (CallType::*MemFunc)();
    return CBMemberTranslator0<Callee, MemFunc>(c, f);
}

template <class P1, class Callee, class MemFunc>
class CBMemberTranslator1 : public CBFunctor1<P1>
{
public:
    CBMemberTranslator1(Callee& c, const MemFunc& m) : CBFunctor1<P1>(thunk, &c, 0, &m, sizeof(MemFunc)) {}
    static void thunk(const CBFunctorBase& ftor, P1 p1)
    {
        Callee* callee = (Callee*)ftor.getCallee();
        MemFunc& memFunc(*(MemFunc*)(ftor.getMemFunc()));
        (callee->*memFunc)(p1);
    }
};

template <class P1, class Callee, class TRT, class CallType, class TP1>
inline CBMemberTranslator1<P1, Callee, TRT (CallType::*)(TP1)> makeFunctor(CBFunctor1<P1>*,
                                                                           Callee& c,
                                                                           TRT (CallType::* const& f)(TP1))
{
    typedef TRT (CallType::*MemFunc)(TP1);
    return CBMemberTranslator1<P1, Callee, MemFunc>(c, f);
}

template <class P1, class RT, class Callee, class MemFunc>
class CBMemberTranslator1wRet : public CBFunctor1wRet<P1, RT>
{
public:
    CBMemberTranslator1wRet(Callee& c, const MemFunc& m) : CBFunctor1wRet<P1, RT>(thunk, &c, 0, &m, sizeof(MemFunc)) {}
    static RT thunk(const CBFunctorBase& ftor, P1 p1)
    {
        Callee* callee = (Callee*)ftor.getCallee();
        MemFunc& memFunc(*(MemFunc*)(ftor.getMemFunc()));
        return (callee->*memFunc)(p1);
    }
};

template <class P1, class RT, class Callee, class TRT, class CallType, class TP1>
inline CBMemberTranslator1wRet<P1, RT, Callee, TRT (CallType::*)(TP1)> makeFunctor(CBFunctor1wRet<P1, RT>*,
                                                                                   Callee& c,
                                                                                   TRT (CallType::* const& f)(TP1))
{
    typedef TRT (CallType::*MemFunc)(TP1);
    return CBMemberTranslator1wRet<P1, RT, Callee, MemFunc>(c, f);
}

template <class P1, class P2, class Callee, class MemFunc>
class CBMemberTranslator2 : public CBFunctor2<P1, P2>
{
public:
    CBMemberTranslator2(Callee& c, const MemFunc& m) : CBFunctor2<P1, P2>(thunk, &c, 0, &m, sizeof(MemFunc)) {}
    static void thunk(const CBFunctorBase& ftor, P1 p1, P2 p2)
    {
        Callee* callee = (Callee*)ftor.getCallee();
        MemFunc& memFunc(*(MemFunc*)(ftor.getMemFunc()));
        (callee->*memFunc)(p1, p2);
    }
};

template <class P1, class P2, class Callee, class TRT, class CallType, class TP1, class TP2>
inline CBMemberTranslator2<P1, P2, Callee, TRT (CallType::*)(TP1, TP2)> makeFunctor(CBFunctor2<P1, P2>*,
                                                                                    Callee& c,
                                                                                    TRT (CallType::* const& f)(TP1,
                                                                                                               TP2))
{
    typedef TRT (CallType::*MemFunc)(TP1, TP2);
    return CBMemberTranslator2<P1, P2, Callee, MemFunc>(c, f);
}

#endif
