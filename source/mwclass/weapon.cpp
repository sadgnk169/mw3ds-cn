// Weapons (OpenMW's MWClass::Weapon): their tooltip
#include <cstdio>

#include "mwbase/session.hpp"
#include "mwclass/classes.hpp"
#include "mwgui/windowmanagerimp.hpp"

void MWClass::Weapon::toolTipStats(Session& s, const Object& o, const InventoryItem* it)
{
	World& w = s.w;
	// Its kind, as OpenMW's tooltips name it: the weapon's skill, one or two handed for the melee ones ("Type: Long
	// Blade, Two Handed")
	if (o.subtype >= 0 && o.subtype <= WEAP_BOLT)
	{
		std::string typeLabel = w.game.gmst("stype", "Type");
		if (typeLabel.empty() || typeLabel.back() != ':')
			typeLabel += ":";
		static const int kSkill[14] = { 22, 5, 5, 4, 4, 4, 7, 6, 6, 23, 23, 23, 23, 23 };
		std::string kind = typeLabel + " " + skillName(w, kSkill[o.subtype]);
		if (o.subtype < WEAP_BOW)
			kind += ", " + (o.subtype == 0 || o.subtype == 1 || o.subtype == 3 || o.subtype == 7
				? w.game.gmst("sonehanded", "One Handed") : w.game.gmst("stwohanded", "Two Handed"));
		s.tip.emplace_back(kind, col::textDim);
	}
	bool ranged = o.subtype >= WEAP_BOW && o.subtype <= WEAP_BOLT;
	auto dmg = [](const auto& d) {
		char a[8], b[8];
		snprintf(a, sizeof(a), "%d", d[0]);
		snprintf(b, sizeof(b), "%d", d[1]);
		return std::vector<std::string>{ a, b };
	};
	if (ranged)
		s.tip.emplace_back(uiShownf("Attack: %s - %s", dmg(o.chop)), col::text);
	else
	{
		s.tip.emplace_back(uiShownf("Chop: %s - %s", dmg(o.chop)), col::text);
		s.tip.emplace_back(uiShownf("Slash: %s - %s", dmg(o.slash)), col::text);
		s.tip.emplace_back(uiShownf("Thrust: %s - %s", dmg(o.thrust)), col::text);
	}
	conditionTip(s, o, it);
}
