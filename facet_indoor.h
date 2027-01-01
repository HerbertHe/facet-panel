#pragma once
#include <cmath>
namespace facet_indoor {
// Each Manager-selected field is independent. An explicitly null value is
// authoritative (unavailable), not permission to substitute a different sensor.
struct Metric {
 float value=NAN;bool owned=false;
 void context(bool present,float reading){if(present){owned=true;value=std::isfinite(reading)?reading:NAN;}else if(owned){owned=false;value=NAN;}}
 bool local(float reading){if(owned)return false;return update(reading);}
 bool unavailable(){return update(NAN);}
 private:
 bool update(float reading){if(!std::isfinite(reading))reading=NAN;if(std::isfinite(value)==std::isfinite(reading)&&(!std::isfinite(reading)||std::abs(value-reading)<=.05f))return false;value=reading;return true;}
};
}
