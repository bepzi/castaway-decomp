#include "target/game/simulator/objectdata/objectdatafactory.h"
#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/utility/strsetimpl.h"
#include "target/game/simulator/objectdata/objfntableimpl.h"
#include "target/game/simulator/objectdata/floatconstantsimpl.h"
#include "target/game/simulator/objectdata/treetablequickdata.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/core/treetab.h"

template <>
StringSet* ObjectDataFactoryQuickData<StringSet>::operator()() const
{ return QuickStringSet::CreateInstance(); }

template <>
StringSet* ObjectDataFactoryIFF<StringSet>::operator()() const
{ return NULL; }

template <>
StringSet* ObjectDataFactoryDatabase<StringSet>::operator()() const
{ return NULL; }

template <>
ObjFnTable* ObjectDataFactoryQuickData<ObjFnTable>::operator()() const
{ return ObjFnTableQuickData::CreateInstance(); }

template <>
ObjFnTable* ObjectDataFactoryIFF<ObjFnTable>::operator()() const
{ return NULL; }

template <>
ObjFnTable* ObjectDataFactoryDatabase<ObjFnTable>::operator()() const
{ return NULL; }

template <>
FloatConstants* ObjectDataFactoryQuickData<FloatConstants>::operator()() const
{ return FloatConstantsQuickData::CreateInstance(); }

template <>
FloatConstants* ObjectDataFactoryIFF<FloatConstants>::operator()() const
{ return NULL; }

template <>
FloatConstants* ObjectDataFactoryDatabase<FloatConstants>::operator()() const
{ return NULL; }

template <>
ITreeTable* ObjectDataFactoryQuickData<ITreeTable>::operator()() const
{ return new TreeTableQuickData; }

template <>
ITreeTable* ObjectDataFactoryIFF<ITreeTable>::operator()() const
{ return NULL; }

template <>
ITreeTable* ObjectDataFactoryDatabase<ITreeTable>::operator()() const
{ return NULL; }
