/*
* MIT License
*
* Copyright (c) 2024 Edgar Bernal (edgar.bernal@gmail.com)
*/

#ifndef BT_EVENT_HEADER
#define BT_EVENT_HEADER

#include <functional>
#include <memory>
#include <vector>
#include <algorithm>
#include <mutex>

namespace Berta
{
    using EventHandlerId = size_t;

    template <typename Argument>
    class Event
    {
    public:
        using Handler = std::function<void(Argument&)>;

    public:
        Event() : m_data(std::make_shared<Data>()) {}
        Event(Event&& other) noexcept = default;
        Event(const Event&) = default;

        Event& operator=(const Event&) = default;
        Event& operator=(Event&& other) noexcept = default;

        [[nodiscard]] EventHandlerId Connect(Handler handler) const
        {
            return AddHandler(std::move(handler));
        }

        [[nodiscard]] EventHandlerId ConnectFront(Handler handler) const
        {
            return AddFrontHandler(std::move(handler));
        }

        [[nodiscard]] EventHandlerId ConnectOnce(Handler handler) const
        {
            return AddHandler(std::move(handler), true);
        }

        void Disconnect(EventHandlerId id) const
        {
            const auto data = m_data;
            if (!data)
            {
                return;
            }

            std::scoped_lock lock(data->ObserverMutex);
            auto it = std::find_if(data->Observers.begin(), data->Observers.end(),
                [id](const StoredHandler& observer)
                {
                    return observer.Id == id;
                });

            if (it != data->Observers.end())
            {
                data->Observers.erase(it);
            }
        }

        [[nodiscard]] std::size_t Length() const
        {
            const auto data = m_data;
            if (!data)
            {
                return 0;
            }

            std::scoped_lock lock(data->ObserverMutex);
            return data->Observers.size();
        }

        void Reset() const
        {
            const auto data = m_data;
            if (!data)
            {
                return;
            }

            std::scoped_lock lock(data->ObserverMutex);
            data->Observers.clear();
        }

        void Emit(Argument& args) const
        {
            const auto data = m_data;
            if (!data)
            {
                return;
            }

            struct SnapshotEntry
            {
                EventHandlerId Id;
                std::weak_ptr<Handler> Callback;
                bool Once;
            };

            std::vector<SnapshotEntry> handlers;
            {
                std::scoped_lock lock(data->ObserverMutex);
                handlers.reserve(data->Observers.size());
                for (const auto& observer : data->Observers)
                {
                    if (!observer.Flags.Triggered)
                    {
                        handlers.emplace_back(SnapshotEntry{
                            observer.Id,
                            observer.Callback,
                            observer.Flags.Once
                        });
                    }
                }
            }

            for (const auto& entry : handlers)
            {
                std::shared_ptr<Handler> callback;
                if (entry.Once)
                {
                    std::scoped_lock lock(data->ObserverMutex);
                    auto it = std::find_if(data->Observers.begin(), data->Observers.end(),
                        [id = entry.Id](const StoredHandler& observer)
                        {
                            return observer.Id == id && !observer.Flags.Triggered;
                        });

                    if (it != data->Observers.end())
                    {
                        it->Flags.Triggered = true;
                        callback = std::move(it->Callback);
                        data->Observers.erase(it);
                    }
                }
                else
                {
                    callback = entry.Callback.lock();
                }

                if (callback)
                {
                    (*callback)(args);

                    if constexpr (requires { { args.Handled } -> std::convertible_to<bool>; })
                    {
                        if (static_cast<bool>(args.Handled))
                        {
                            break;
                        }
                    }
                }
            }
        }
    
    private:
        struct StoredHandler
        {
            EventHandlerId Id;
            std::shared_ptr<Handler> Callback;
            struct
            {
                bool Once : 1;
                bool Triggered : 1;
            } Flags;
        };

        using HandlerList = std::vector<StoredHandler>;

        struct Data
        {
            EventHandlerId IdCounter = 0;
            HandlerList Observers;
            std::mutex ObserverMutex;
        };

        std::shared_ptr<Data> m_data;

        EventHandlerId AddHandler(Handler handler, bool once = false) const
        {
            const auto data = m_data;
            std::scoped_lock lock(data->ObserverMutex);
            const EventHandlerId id = data->IdCounter++;
            data->Observers.emplace_back(StoredHandler{ id, std::make_shared<Handler>(std::move(handler)), { once, false } });
            return id;
        }

        EventHandlerId AddFrontHandler(Handler handler, bool once = false) const
        {
            const auto data = m_data;
            std::scoped_lock lock(data->ObserverMutex);
            const EventHandlerId id = data->IdCounter++;
            data->Observers.emplace(data->Observers.begin(), StoredHandler{ id, std::make_shared<Handler>(std::move(handler)), { once, false } });
            return id;
        }
    };
}

#endif