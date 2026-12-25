#ifndef YGGDRASIL_PLUGINS_ACQUISITION_ELECTRODE_PLACES_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_ELECTRODE_PLACES_H_

#include <QPointF>
#include <QString>
#include <optional>

namespace yggdrasil {

// Place of an electrode on the head seen from above. Cz in the middle is
// (0, 0), x goes to the right ear, y to the nose, and both are 1 away from it.
// Empty when the 10-20 system does not have this name.
std::optional<QPointF> PlaceOfElectrode(const QString& name);

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_ELECTRODE_PLACES_H_
