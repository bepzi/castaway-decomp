#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_OBJECTDATAFACTORY_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_OBJECTDATAFACTORY_H

#include "target/game/simulator/objectdata/behaviortree_enums.h"

class FloatConstants;
class ITreeTable;
class ObjFnTable;
class StringSet;

template <class T>
class ObjectDataFactory
{
public:
    virtual T* operator()() const = 0;
    virtual tObjectDataType GetDataSourceType() const = 0;
};

template <class T>
class ObjectDataFactoryQuickData : public ObjectDataFactory<T>
{
public:
    virtual T* operator()() const;
    virtual tObjectDataType GetDataSourceType() const { return kObjectDataTypeQuickData; }
};

template <class T>
class ObjectDataFactoryIFF : public ObjectDataFactory<T>
{
public:
    virtual T* operator()() const;
    virtual tObjectDataType GetDataSourceType() const { return kObjectDataTypeIFF; }
};

template <class T>
class ObjectDataFactoryDatabase : public ObjectDataFactory<T>
{
public:
    virtual T* operator()() const;
    virtual tObjectDataType GetDataSourceType() const { return kObjectDataTypeDatabase; }
};

template <>
StringSet* ObjectDataFactoryQuickData<StringSet>::operator()() const;
template <>
StringSet* ObjectDataFactoryIFF<StringSet>::operator()() const;
template <>
StringSet* ObjectDataFactoryDatabase<StringSet>::operator()() const;
template <>
FloatConstants* ObjectDataFactoryQuickData<FloatConstants>::operator()() const;
template <>
FloatConstants* ObjectDataFactoryIFF<FloatConstants>::operator()() const;
template <>
FloatConstants* ObjectDataFactoryDatabase<FloatConstants>::operator()() const;
template <>
ObjFnTable* ObjectDataFactoryQuickData<ObjFnTable>::operator()() const;
template <>
ObjFnTable* ObjectDataFactoryIFF<ObjFnTable>::operator()() const;
template <>
ObjFnTable* ObjectDataFactoryDatabase<ObjFnTable>::operator()() const;
template <>
ITreeTable* ObjectDataFactoryQuickData<ITreeTable>::operator()() const;
template <>
ITreeTable* ObjectDataFactoryIFF<ITreeTable>::operator()() const;
template <>
ITreeTable* ObjectDataFactoryDatabase<ITreeTable>::operator()() const;

#endif
