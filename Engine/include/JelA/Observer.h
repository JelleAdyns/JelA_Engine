#ifndef OBSERVER_H
#define OBSERVER_H

#include <vector>
#include "Misc/Defines.h"
namespace jela
{
    template <typename...>
    class Observer;

    template <typename>         class IsObserver : public std::false_type {};
    template <typename... Args> class IsObserver<Observer<Args...>> : public std::true_type {};
    template <>                 class IsObserver<Observer<>> : public std::true_type {};

    template <typename T>
    concept cObserverSpecialization = IsObserver<std::remove_cvref_t<T>>::value;

    template <cObserverSpecialization ObserverType, bool SINGULAR_OBSERVER = false>
    class Subject;

    template <typename... Args>
    class Subject<Observer<Args...>, false> final
    {
        using Obs = Observer<Args...>;
    public:
        Subject() = default;
        ~Subject()
        {
            for (Obs* pObserver : m_pVecObservers)
                pObserver->OnSubjectDestroy(this);
        }

        Subject(const Subject& other):
            m_pVecObservers{other.m_pVecObservers}
        {
            for (Obs* pObserver : m_pVecObservers)
                pObserver->OnSubjectCopied(&other, this);
        }
        Subject(Subject&& other) noexcept:
            m_pVecObservers{std::exchange(other.m_pVecObservers, {})}
        {
            for (Obs* pObserver : m_pVecObservers)
                pObserver->OnSubjectMoved(&other, this);
        }
        Subject& operator= (const Subject& other)
        {
            if (&other == this) return *this;
            m_pVecObservers = other.m_pVecObservers;
            for (Obs* pObserver : m_pVecObservers)
                pObserver->OnSubjectCopied(&other, this);
            return *this;
        }
        Subject& operator= (Subject&& other) noexcept
        {
            if (&other == this) return *this;
            m_pVecObservers = std::exchange(other.m_pVecObservers, {});
            for (Obs* pObserver : m_pVecObservers)
                pObserver->OnSubjectMoved(&other, this);
            return *this;
        }

        void AddObserver(Obs* pObserver)
        {
            if (pObserver)
            {
                if (!HasObserver(pObserver)) m_pVecObservers.emplace_back(pObserver);
                else OutputDebugString(_T("Observer already subscribed to Subject."));
            }
            else OutputDebugString(_T("Tried to add a nullptr to the Subject."));
        }
        void RemoveObserver(Obs* pObserver)
        {
            if (!m_pVecObservers.empty() && pObserver)
            {
                auto amountErased = std::erase(m_pVecObservers, pObserver);
                if (amountErased == 0) OutputDebugString(_T("Couldn't find Observer to remove in the vector. Continuing.\n"));
            }
        }
        bool HasObserver(Obs* pObserver)
        {
            return std::ranges::find(m_pVecObservers, pObserver) != m_pVecObservers.cend();
        }
        void NotifyObservers(Args... args)
        {
            for (Obs* pObserver : m_pVecObservers)
            {
                pObserver->Notify(std::forward<Args>(args)...);
            }
        }

        void Swap(Subject& other)
        {
            std::swap(m_pVecObservers, other.m_pVecObservers);
        }
    private:
        std::vector<Obs*> m_pVecObservers;
    };

    template <typename... Args>
    class Subject<Observer<Args...>, true> final
    {
        using Obs = Observer<Args...>;
    public:
        Subject() = default;
        ~Subject() { if (m_pObserver) m_pObserver->OnSubjectDestroy(this); }

        Subject(const Subject& other):
            m_pObserver{other.m_pObserver}
        {
            if (m_pObserver) m_pObserver->OnSubjectCopied(&other, this);
        }
        Subject(Subject&& other) noexcept:
            m_pObserver{std::exchange(other.m_pObserver, {})}
        {
            if (m_pObserver) m_pObserver->OnSubjectMoved(&other, this);
        }
        Subject& operator= (const Subject& other)
        {
            if (&other == this) return *this;
            m_pObserver = other.m_pObserver;
            if (m_pObserver) m_pObserver->OnSubjectCopied(&other, this);
            return *this;
        }
        Subject& operator= (Subject&& other) noexcept
        {
            if (&other == this) return *this;
            m_pObserver = std::exchange(other.m_pObserver, {});
            if (m_pObserver) m_pObserver->OnSubjectMoved(&other, this);
            return *this;
        }

        void SetObserver(Obs* pObserver)
        {
            if (pObserver)
            {
                if (m_pObserver != pObserver) m_pObserver = pObserver;
                else OutputDebugString(_T("Observer already subscribed to Subject."));
            }
            else OutputDebugString(_T("Tried to set the Observer of the Subject, but the Observer was a nullptr."));
        }
        void ResetObserver()
        {
            m_pObserver = nullptr;
        }
        void RemoveObserver(Obs* pObserver)
        {
            if (m_pObserver == pObserver) m_pObserver = nullptr;
            else OutputDebugString(_T("Tried to remove a different Observer from the Subject. Continuing.\n"));
        }
        void NotifyObserver(Args... args)
        {
            if (m_pObserver) m_pObserver->Notify(std::forward<Args>(args)...);
        }

        void Swap(Subject& other)
        {
            std::swap(m_pObserver, other.m_pObserver);
        }
    private:
        Obs* m_pObserver;
    };

    template <typename... Args>
    class Observer
    {
    public:
        using ObsType = Observer<Args...>;
        using Multi = Subject<ObsType, false>;
        using Single = Subject<ObsType, true>;

        virtual void Notify(Args... args) = 0;

        virtual void OnSubjectDestroy(Multi* pSubject) = 0;
        virtual void OnSubjectCopied(Multi* pCopiedSubject, Multi* pOverwrittenSubject) = 0;
        virtual void OnSubjectMoved(Multi* pPrevSubject, Multi* pNewSubject) = 0;

        virtual void OnSubjectDestroy(Single* pSubject) = 0;
        virtual void OnSubjectCopied(Single* pCopiedSubject, Single* pOverwrittenSubject) = 0;
        virtual void OnSubjectMoved(Single* pPrevSubject, Single* pNewSubject) = 0;

    protected:
        ~Observer() = default;

    };

using f  = Subject<Observer<int,void>, true>;

}


#endif // !OBSERVER_H