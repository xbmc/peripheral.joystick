/*
 *  Copyright (C) 2016-2021 Garrett Brown
 *  Copyright (C) 2016-2021 Team Kodi
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSE.md for more information.
 */

#pragma once

/*
 * Derived from udev_joypad.c in the RetroArch project.
 */

/*  RetroArch - A frontend for libretro.
 *  Copyright (C) 2010-2015 - Hans-Kristian Arntzen
 *  Copyright (C) 2011-2016 - Daniel De Matteis
 *
 *  RetroArch is free software: you can redistribute it and/or modify it under the terms
 *  of the GNU General Public License as published by the Free Software Found-
 *  ation, either version 3 of the License, or (at your option) any later version.
 *
 *  RetroArch is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
 *  without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 *  PURPOSE.  See the GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License along with RetroArch.
 *  If not, see <http://www.gnu.org/licenses/>.
 */

#include "api/Joystick.h"

#include <array>
#include <chrono>
#include <linux/input.h>
#include <map>
#include <mutex>
#include <sys/types.h>

struct udev_device;

namespace JOYSTICK
{
  class CJoystickUdev : public CJoystick
  {
  public:
    enum
    {
      MOTOR_STRONG = 0,
      MOTOR_WEAK   = 1,
      MOTOR_COUNT  = 2,
    };

    CJoystickUdev(udev_device* dev, const char* path);
    virtual ~CJoystickUdev(void) { Deinitialize(); }

    // implementation of CJoystick
    virtual bool Equals(const CJoystick* rhs) const override;
    virtual bool Initialize(void) override;
    virtual void Deinitialize(void) override;
    virtual void ProcessEvents(void) override;
#if defined(HAVE_PERIPHERAL_JOYSTICK_BATTERY)
    virtual bool GetBattery(JOYSTICK_BATTERY& battery) override;
#endif

    // udev API
    bool IsInitialized() const { return m_bInitialized; }

  protected:
    // implementation of CJoystick
    virtual bool ScanEvents(void) override;
    bool SetMotor(unsigned int motorIndex, float magnitude);

  private:
    void UpdateMotorState(const std::array<uint16_t, MOTOR_COUNT>& motors);
    void Play(bool bPlayStop);
    void Close(void);

    struct Axis
    {
      unsigned int  axisIndex;
      input_absinfo axisInfo;
    };

    bool OpenJoystick();
    bool GetProperties();

#if defined(HAVE_PERIPHERAL_JOYSTICK_MOTION)
    // Motion sensor, a separate input device of the same HID device
    void FindMotionSensor(udev_device* dev);
    bool OpenMotionSensor();
    void ReadMotionAxes();
    void ScanMotionEvents();
    void ReportMotion();
    void CloseMotionSensor();
#endif

    // Udev properties
    udev_device* m_dev;
    std::string  m_path;
    std::string  m_syspath;
    dev_t        m_deviceNumber;
    int          m_fd;
    bool         m_bInitialized;
    int          m_effect;

    // Joystick properties
    std::map<unsigned int, unsigned int> m_button_bind; // Maps keycodes -> button
    std::map<unsigned int, Axis>         m_axes_bind;   // Maps keycodes -> axis and axis info
    std::array<uint16_t, MOTOR_COUNT>    m_motors;
    std::array<uint16_t, MOTOR_COUNT>    m_previousMotors;

#if defined(HAVE_PERIPHERAL_JOYSTICK_MOTION)
    // Motion sensor properties
    std::string m_motionPath;
    int m_motionFd = -1;
    bool m_motionPermissionDenied = false;
    std::chrono::steady_clock::time_point m_created;
    std::chrono::steady_clock::time_point m_nextMotionSearch;
    bool m_motionReported = false;
    bool m_motionDropped = false;
    std::array<int, JOYSTICK_MOTION_AXIS_COUNT> m_motionResolution{};
    std::array<int, JOYSTICK_MOTION_AXIS_COUNT> m_motionRaw{};
#endif
    std::recursive_mutex m_mutex;
  };
}
