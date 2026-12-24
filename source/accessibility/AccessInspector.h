/* AccessInspector.h
Copyright (c) 2026 by the Endless Sky Accessibility contributors

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

Endless Sky is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <https://www.gnu.org/licenses/>.
*/

#pragma once

#include "../AI.h"
#include "../Engine.h"
#include "../MainPanel.h"
#include "../MapDetailPanel.h"
#include "../MapPanel.h"
#include "../MapPlanetCard.h"
#include "../MapOutfitterPanel.h"
#include "../MapSalesPanel.h"
#include "../MapShipyardPanel.h"
#include "../MissionPanel.h"
#include "../Panel.h"

#include <list>
#include <memory>



// Read-only (and, for the review cursor, carefully limited) access to the
// private state of game classes. Every class that needs to be inspected
// declares "friend class AccessInspector", so the accessibility layer never
// needs to change how those classes work.
class AccessInspector {
public:
	// Engine (only while the calculation thread is idle).
	static const std::list<std::shared_ptr<Ship>> &Ships(const Engine &engine) { return engine.ships; }
	static const AsteroidField &Asteroids(const Engine &engine) { return engine.asteroids; }
	static const std::list<std::shared_ptr<Flotsam>> &FlotsamList(const Engine &engine) { return engine.flotsam; }
	static const std::vector<Projectile> &Projectiles(const Engine &engine) { return engine.projectiles; }
	static const Information &HudInfo(const Engine &engine) { return engine.info; }
	static bool &TimePaused(Engine &engine) { return engine.timePaused; }
	static AI &GetAI(Engine &engine) { return engine.ai; }

	// Main panel.
	static Engine &GetEngine(MainPanel &panel) { return panel.engine; }

	// Map panels.
	static const System *SelectedSystem(const MapPanel &p) { return p.selectedSystem; }
	static const DistanceMap &Distances(const MapPanel &p) { return p.distance; }
	// The map's colouring value for a system (in outfitter and shipyard maps,
	// 1 means the selected item is sold there).
	static double SystemValue(const MapPanel &p, const System *system) { return p.SystemValue(system); }
	static const Outfit *MapOutfit(const MapOutfitterPanel &p) { return p.selected; }
	static const Ship *MapShipModel(const MapShipyardPanel &p) { return p.selected; }
	static int Commodity(const MapPanel &p) { return p.commodity; }
	static void Select(MapPanel &p, const System *system) { p.Select(system); }
	static void SetSelectedSystem(MapPanel &p, const System *system)
	{
		p.selectedSystem = system;
		p.UpdateCache();
		p.CenterOnSystem(system);
	}
	static bool PlanetViewSelected(const MapDetailPanel &p) { return p.isPlanetViewSelected; }
	static const Planet *SelectedCard(const MapDetailPanel &p)
	{
		for(const MapPlanetCard &card : p.planetCards)
			if(card.IsSelected())
				return card.GetPlanet();
		return nullptr;
	}

	// Missions.
	static const std::list<Mission> &Available(const MissionPanel &p) { return p.available; }
	static const std::list<Mission> &Accepted(const MissionPanel &p) { return p.accepted; }
	static std::list<Mission>::const_iterator AvailableIt(const MissionPanel &p) { return p.availableIt; }
	static std::list<Mission>::const_iterator AcceptedIt(const MissionPanel &p) { return p.acceptedIt; }
	static bool CanAccept(const MissionPanel &p) { return p.CanAccept(); }
};
