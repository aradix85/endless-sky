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
#include "../BoardingPanel.h"
#include "../Engine.h"
#include "../ItemInfoDisplay.h"
#include "../LogbookPanel.h"
#include "../MainPanel.h"
#include "../MapDetailPanel.h"
#include "../MapPanel.h"
#include "../MapPlanetCard.h"
#include "../MapOutfitterPanel.h"
#include "../MapSalesPanel.h"
#include "../MapShipyardPanel.h"
#include "../MessageLogPanel.h"
#include "../MissionPanel.h"
#include "../Panel.h"
#include "../PlayerInfoPanel.h"
#include "../ShipInfoDisplay.h"
#include "../ShipInfoPanel.h"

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

	// Item info displays.
	static const std::vector<std::string> &AttributeLabels(const ItemInfoDisplay &d) { return d.attributeLabels; }
	static const std::vector<std::string> &AttributeValues(const ItemInfoDisplay &d) { return d.attributeValues; }
	static std::vector<std::string> EnergyHeatLines(const ShipInfoDisplay &d)
	{
		std::vector<std::string> lines;
		for(size_t i = 0; i < d.attributeHeaderLabels.size() && i < d.attributeHeaderValues.size(); ++i)
			lines.push_back(d.attributeHeaderLabels[i] + " " + d.attributeHeaderValues[i]);
		for(size_t i = 0; i < d.tableLabels.size() && i < d.energyTable.size() && i < d.heatTable.size(); ++i)
			lines.push_back(d.tableLabels[i] + ": energy " + d.energyTable[i] + ", heat " + d.heatTable[i]);
		return lines;
	}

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

	// Boarding.
	static int BoardingSelected(const BoardingPanel &p) { return p.selected; }
	static const std::string &BoardingMessages(const BoardingPanel &p) { return p.messages; }
	static bool IsCapturing(const BoardingPanel &p) { return p.isCapturing; }
	static bool CanTake(const BoardingPanel &p) { return p.CanTake() == BoardingPanel::CanTakeResult::CAN_TAKE; }
	static std::string CannotTakeReason(const BoardingPanel &p)
	{
		switch(p.CanTake())
		{
			case BoardingPanel::CanTakeResult::TARGET_YOURS: return "This ship is yours.";
			case BoardingPanel::CanTakeResult::NO_SELECTION: return "Nothing selected.";
			case BoardingPanel::CanTakeResult::NO_CARGO_SPACE: return "Not enough cargo space.";
			case BoardingPanel::CanTakeResult::CAN_TAKE: return "";
			default: return "Cannot take this.";
		}
	}
	static bool CanCapture(const BoardingPanel &p) { return p.CanCapture(); }
	static bool CanAttack(const BoardingPanel &p) { return p.CanAttack(); }
	static bool CanExit(const BoardingPanel &p) { return p.CanExit(); }
	static const std::shared_ptr<Ship> &You(const BoardingPanel &p) { return p.you; }
	static const CaptureOdds &AttackOdds(const BoardingPanel &p) { return p.attackOdds; }
	static const CaptureOdds &DefenseOdds(const BoardingPanel &p) { return p.defenseOdds; }
	static const std::shared_ptr<Ship> &Victim(const BoardingPanel &p) { return p.victim; }
	static std::string PlunderLine(const BoardingPanel &p, int index)
	{
		if(index < 0 || index >= static_cast<int>(p.plunder.size()))
			return std::string();
		const auto &item = p.plunder[static_cast<size_t>(index)];
		std::string line = item.Name() + ", " + std::to_string(item.Count()) + (item.Count() == 1 ? " unit" : " units");
		if(!item.Size().empty())
			line += ", size " + item.Size();
		line += ", value " + item.Value();
		if(item.InCargo())
			line += ", in cargo";
		return line;
	}
	static int PlunderCount(const BoardingPanel &p) { return static_cast<int>(p.plunder.size()); }

	// Player info panel.
	static const InfoPanelState &InfoState(const PlayerInfoPanel &p) { return p.panelState; }

	// Ship info panel.
	static const InfoPanelState &InfoState(const ShipInfoPanel &p) { return p.panelState; }
	static const ShipInfoDisplay &Info(const ShipInfoPanel &p) { return p.info; }
	// Choose what C or J jettisons, as a click on the cargo list would.
	static void SelectDump(ShipInfoPanel &p, const std::string &commodity, const Outfit *plunder,
		const Outfit *outfit)
	{
		p.selectedCommodity = commodity;
		p.selectedPlunder = plunder;
		p.selectedOutfit = outfit;
	}
	static bool CanDump(const ShipInfoPanel &p) { return p.CanDump(); }
	static void ClearDrag(ShipInfoPanel &p) { p.draggingIndex = -1; }

	// Logbook and message log.
	static std::string LogbookSelection(const LogbookPanel &p) { return p.selection.first + " " + p.selection.second; }
	// Heading and text of each entry on the selected logbook page.
	static std::vector<std::pair<std::string, std::string>> LogbookPage(const LogbookPanel &p)
	{
		std::vector<std::pair<std::string, std::string>> result;
		auto it = p.sections.find(p.selection.first);
		if(it == p.sections.end())
			return result;
		auto sit = it->second.find(p.selection.second);
		if(sit == it->second.end())
			return result;
		for(const auto &entry : sit->second.entries)
		{
			std::string text;
			for(const BookEntry::Item &item : entry.body.items)
				if(const std::string *paragraph = std::get_if<std::string>(&item))
					text += (text.empty() ? "" : " ") + *paragraph;
			result.emplace_back(entry.heading, text);
		}
		return result;
	}

};
