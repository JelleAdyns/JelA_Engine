#ifndef OBSERVINGOBJECT_H
#define OBSERVINGOBJECT_H

#include "Observer.h"
#include "Misc/Concepts.h"

namespace jela
{
    template <cExchangable T>
    struct ObjectObserved
    {
        template <typename ...Args>
        ObjectObserved(Args&&... args) : object{ args... } {}

        ~ObjectObserved() { pOnResourceDestroy.NotifyObservers(); }

        ObjectObserved(const ObjectObserved&) = default;
        ObjectObserved(ObjectObserved&&) noexcept = default;
        ObjectObserved& operator= (const ObjectObserved&) = default;
        ObjectObserved& operator= (ObjectObserved&&) noexcept = default;

        Subject<Observer<>>* GetSubject() const {return &pOnResourceDestroy;}

        T object;
    private:
        mutable Subject<Observer<>> pOnResourceDestroy{};
    };



    template <bool SUBJECT_HAS_SINGULAR_OBSERVER, cEasyConstruct ObjectType, typename ...SubjectArgs>
    struct ObservingObject : public Observer<SubjectArgs...>
    {
        virtual ~ObservingObject() { RemoveFromSubject(); }

        ObservingObject(const ObservingObject& other);
        ObservingObject(ObservingObject&& other) noexcept;
        ObservingObject& operator= (const ObservingObject& other);
        ObservingObject& operator= (ObservingObject&& other) noexcept;

        void swap(ObservingObject& other) noexcept;
        friend void swap(ObservingObject& a, ObservingObject& b) noexcept { a.swap(b); }

    protected:

        using Obs = Observer<SubjectArgs...>;
        using Subj =        Subject<Obs, SUBJECT_HAS_SINGULAR_OBSERVER>;
        using NonUsedSubj = Subject<Obs, !SUBJECT_HAS_SINGULAR_OBSERVER>;

        // Constructors
        ObservingObject() = default;
        explicit ObservingObject(Subj* pSubject, const ObjectType& value);
        explicit ObservingObject(Subj* pSubject, ObjectType&& value);
        template <typename U>
        explicit ObservingObject(const ObjectObserved<U>& observedObject, const ObjectType& value);
        template <typename U>
        explicit ObservingObject(const ObjectObserved<U>& observedObject, ObjectType&& value);


        // Interface implementations
        void Notify(SubjectArgs...) override {};
        void OnSubjectDestroy(Subj* pSubject) override
        {
            if (pSubject == m_pSubject) ResetSubject();
        }
        void OnSubjectCopied(Subj* pCopiedSubject, Subj* pOverwrittenSubject ) override
        {
            if (pOverwrittenSubject == m_pSubject) m_pSubject = pCopiedSubject;
        }
        void OnSubjectMoved(Subj* pPrevSubject, Subj* pNewSubject ) override
        {
            if (pPrevSubject == m_pSubject) m_pSubject = pNewSubject;
        }
        void OnSubjectDestroy(NonUsedSubj*) override{}
        void OnSubjectCopied(NonUsedSubj*, NonUsedSubj* ) override{}
        void OnSubjectMoved(NonUsedSubj*, NonUsedSubj* ) override{}

        // Observing Object Value
        void SetValue(const ObjectType& newValue) { m_ValueObservingTheObject = newValue; }
        void ResetValue() { m_ValueObservingTheObject = ObjectType{}; }
        const ObjectType& GetValue() const {return m_ValueObservingTheObject;}

        // Subject
        void AddToSubject() { if (m_pSubject) m_pSubject->AddObserver(this); }
        void RemoveFromSubject() { if (m_pSubject) m_pSubject->RemoveObserver(this); }
        void ResetSubject() { m_pSubject = nullptr; }
        const Subj* GetSubject() const {return m_pSubject;}

    private:

        ObjectType m_ValueObservingTheObject{};
        Subj* m_pSubject{};
    };

    template <typename ResourceType>
    struct ResourcePtr final : public ObservingObject<false, const ResourceType*>
    {

        using ObservingType = const ResourceType*;

        ResourcePtr() = default;
        explicit ResourcePtr(const ObjectObserved<ResourceType>& observerdObject):
            ObservingObject<false, ObservingType>{observerdObject, &observerdObject.object}
        {}

        ObservingType get() const { return GetValue(); }
        explicit operator bool() const { return GetValue(); };

        const ResourceType& operator*() const;
        ObservingType operator->() const;

    protected:
        using ObservingObject<false, ObservingType>::GetValue;
        using ObservingObject<false, ObservingType>::ResetValue;

        void Notify() override { ResetValue(); }

    };

    //----------------------------------------------------------------------------------------------------------------------
    // ObservingObject
    template <bool SINGULAR, cEasyConstruct ObjT, typename ...Args>
    ObservingObject<SINGULAR, ObjT, Args...>::ObservingObject(const ObservingObject& other):
        m_ValueObservingTheObject{other.m_ValueObservingTheObject},
        m_pSubject{other.m_pSubject}
    {
        AddToSubject();
    }
    template <bool SINGULAR, cEasyConstruct ObjT, typename ...Args>
    ObservingObject<SINGULAR, ObjT, Args...>::ObservingObject(ObservingObject&& other) noexcept:
        m_ValueObservingTheObject{std::exchange(other.m_ValueObservingTheObject, {})},
        m_pSubject{std::exchange(other.m_pSubject, nullptr)}
    {
        if (m_pSubject) m_pSubject->RemoveObserver(&other);
        AddToSubject();
    }
    template <bool SINGULAR, cEasyConstruct ObjT, typename ...Args>
    ObservingObject<SINGULAR, ObjT, Args...>& ObservingObject<SINGULAR, ObjT, Args...>::operator=(const ObservingObject& other)
    {
        ObservingObject{ other }.swap(*this);
        return *this;
    }
    template <bool SINGULAR, cEasyConstruct ObjT, typename ...Args>
    ObservingObject<SINGULAR, ObjT, Args...>& ObservingObject<SINGULAR, ObjT, Args...>::operator=(ObservingObject&& other) noexcept
    {
        ObservingObject{ std::move(other) }.swap(*this);
        return *this;
    }
    template <bool SINGULAR, cEasyConstruct ObjT, typename ...Args>
    void ObservingObject<SINGULAR, ObjT, Args...>::swap(ObservingObject& other) noexcept
    {
        other.RemoveFromSubject();
        RemoveFromSubject();

        std::swap(m_ValueObservingTheObject, other.m_ValueObservingTheObject);
        std::swap(m_pSubject, other.m_pSubject);

        other.AddToSubject();
        AddToSubject();
    }
    template <bool SINGULAR, cEasyConstruct ObjT, typename ...Args>
    ObservingObject<SINGULAR, ObjT, Args...>::ObservingObject(Subj* pSubject, const ObjT& value):
        m_ValueObservingTheObject{value},
        m_pSubject{pSubject}
    {
        AddToSubject();
    }
    template <bool SINGULAR, cEasyConstruct ObjT, typename ...Args>
    ObservingObject<SINGULAR, ObjT, Args...>::ObservingObject(Subj* pSubject, ObjT&& value):
        m_ValueObservingTheObject{std::move(value)},
        m_pSubject{pSubject}
    {
        AddToSubject();
    }

    template <bool SINGULAR, cEasyConstruct ObjT, typename ...Args>
    template <typename U>
    ObservingObject<SINGULAR, ObjT, Args...>::ObservingObject(const ObjectObserved<U>& observedObject, const ObjT& value):
        ObservingObject{observedObject.GetSubject(), std::forward<ObjT>(value)}
    {}
    template <bool SINGULAR, cEasyConstruct ObjT, typename ...Args>
    template <typename U>
    ObservingObject<SINGULAR, ObjT, Args...>::ObservingObject(const ObjectObserved<U>& observedObject, ObjT&& value):
        ObservingObject{observedObject.GetSubject(), std::forward<ObjT>(value)}
    {}

    //----------------------------------------------------------------------------------------------------------------------

    //----------------------------------------------------------------------------------------------------------------------
    // ResourcePtr
    template <typename ResourceType>
    const ResourceType& ResourcePtr<ResourceType>::operator*() const
    {
        if (GetValue() == nullptr) throw std::runtime_error(
            "ObservingObject's value was nullptr when trying to dereference it using the '*' operator!");
        return *GetValue();
    }
    template <typename ResourceType>
    ResourcePtr<ResourceType>::ObservingType ResourcePtr<ResourceType>::operator->() const
    {
        if (GetValue() == nullptr) throw std::runtime_error(
            "ObservingObject's value was nullptr when trying to acces it using the '->' operator!");
        return GetValue();
    }
    //----------------------------------------------------------------------------------------------------------------------
}
#endif //OBSERVINGOBJECT_H
