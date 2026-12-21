// SPDX-License-Identifier: MIT
#pragma once
#include <pm/engines/strike/hand.hpp>
#include <pm/engines/strike/contact.hpp>

namespace chispa {
// A strike carries physical inputs only. Names and MIDI articulations are
// resolved by the execution bank before entering the resonator.
struct Impact {
    pm::engines::strike::hand::Location point{pm::engines::strike::hand::head,64,31};
    double velocity=.85,hardness=.64,mass=45,diameter=14,flex=20,friction=.3,restitution=.45;
    double angle=0,contactPoint=0,speed=0,direction=0,follow=0;
    double withdrawAfter=0,withdrawal=100;
    bool withdraw=true;
};
}
