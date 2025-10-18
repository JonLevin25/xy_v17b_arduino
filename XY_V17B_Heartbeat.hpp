#ifndef XY_V17B_HEARTBEAT_HPP
#define XY_V17B_HEARTBEAT_HPP

#include "XY_V17B.h"

#define IF_XY_V17B_IS_ALIVE_NO_UPDATE(heartbeat, stuff)                     \
    if (heartbeat->is_alive())                                              \
    {                                                                       \
        stuff;                                                              \
    }                                                                       \
    else                                                                    \
    {                                                                       \
        Serial.println("XY_V17B: operation failed! (No module heartbeat)"); \
    }

#define IF_XY_V17B_IS_ALIVE(heartbeat, stuff)                               \
    if (heartbeat->update())                                                \
    {                                                                       \
        stuff;                                                              \
    }                                                                       \
    else                                                                    \
    {                                                                       \
        Serial.println("XY_V17B: operation failed! (No module heartbeat)"); \
    }

class XY_V17B_Heartbeat
{
public:
    XY_V17B_Heartbeat(XY_V17B *instance, uint32_t millis_interval, size_t request_timeout_millis = 100)
        : _instance(instance),
          _millis_interval(millis_interval), _request_timeout_millis(request_timeout_millis)
    {
        this->_last_heartbeat = 0;
        this->_is_alive = false;
    }

    bool update()
    {
        bool old_status = _is_alive;
        uint32_t cur_millis = millis();
        // Serial.printf("XY_V17B_HeartBeat: cur_millis: %d, last_heartbeat: %d, millis_interval: %d\n",
        //               cur_millis, _last_heartbeat, _millis_interval);
        if (cur_millis > _last_heartbeat + _millis_interval)
        {
            _last_heartbeat = cur_millis;
            force_heartbeat();
        }

        if (old_status != _is_alive)
        {
            Serial.println(_is_alive
                               ? "XY_V17B_HeartBeat: Module IsAlive!"
                               : "XY_V17B_HeartBeat: Can't find module!");
        }

        return _is_alive;
    }

    bool force_heartbeat()
    {
        Serial.println("XY_V17B <HeartBeat>...");
        XY_V17B::PlayMode play_mode = _instance->get_play_mode(_request_timeout_millis);
        _is_alive = play_mode != XY_V17B::PlayMode::UnknownOrError;

        return _is_alive;
    }

    bool
    is_alive()
    {
        return _is_alive;
    }

private:
    XY_V17B *_instance;
    uint32_t _millis_interval;
    uint32_t _last_heartbeat;
    size_t _request_timeout_millis;
    bool _is_alive;
};

#endif // XY_V17B_HEARTBEAT_HPP