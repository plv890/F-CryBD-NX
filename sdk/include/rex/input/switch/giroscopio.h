// The six-axis sensor of whatever controller a player holds. Include after <switch.h>.
#pragma once

#include <array>

#include <switch.h>

namespace rex::input::nx {

class Giroscopio {
 public:
  // Turns per second about the controller's side axis (nose up) and vertical axis (to the left). false: no sensor.
  bool Leer(HidNpadIdType id, float& cabeceo, float& guinada) {
    HidNpadStyleTag estilo{};
    int n = 1, usar = 0;
    if (id == HidNpadIdType_Handheld) {
      estilo = HidNpadStyleTag_NpadHandheld;
    } else {
      const uint32_t puestos = hidGetNpadStyleSet(id);
      if (puestos & HidNpadStyleTag_NpadFullKey) {
        estilo = HidNpadStyleTag_NpadFullKey;
      } else if (puestos & HidNpadStyleTag_NpadJoyDual) {
        estilo = HidNpadStyleTag_NpadJoyDual, n = 2, usar = 1;  // the right hand aims
      } else if (puestos & HidNpadStyleTag_NpadJoyLeft) {
        estilo = HidNpadStyleTag_NpadJoyLeft;
      } else if (puestos & HidNpadStyleTag_NpadJoyRight) {
        estilo = HidNpadStyleTag_NpadJoyRight;
      } else {
        return false;
      }
    }
    if (estilo != estilo_ || id != id_) {
      Parar();
      std::array<HidSixAxisSensorHandle, 2> h{};
      if (R_FAILED(hidGetSixAxisSensorHandles(h.data(), n, id, estilo)) || R_FAILED(hidStartSixAxisSensor(h[usar]))) {
        return false;
      }
      sensor_ = h[usar];
      estilo_ = estilo;
      id_ = id;
    }
    HidSixAxisSensorState s{};
    if (!hidGetSixAxisSensorStates(sensor_, &s, 1)) return false;
    cabeceo = s.angular_velocity.x;
    // Far Cry 4's mix: a console held upright turns about y, one lying flat about z.
    guinada = s.angular_velocity.y + 0.65f * s.angular_velocity.z;
    return true;
  }
  void Parar() {
    if (estilo_) hidStopSixAxisSensor(sensor_);
    estilo_ = HidNpadStyleTag{};
  }

 private:
  HidSixAxisSensorHandle sensor_{};
  HidNpadStyleTag estilo_{};
  HidNpadIdType id_{};
};

}  // namespace rex::input::nx
