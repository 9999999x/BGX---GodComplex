#include "god_trist.h"
#include "../plugin_sdk/plugin_sdk.hpp"
#include <bitset>
#include <iostream>
#include <regex>

namespace god_trist
{
#define DMG_DRAW_COLOR (D3DCOLOR_ARGB ( 90, 0, 0, 0 ))

	script_spell* q = nullptr;
	script_spell* w = nullptr;
	script_spell* e = nullptr;
	script_spell* r = nullptr;

	script_spell* flash = nullptr;

	TreeTab* main_tab = nullptr;

	namespace hunt
	{
		TreeEntry* info = nullptr;
		TreeEntry* drawing = nullptr;
		TreeEntry* semi_e = nullptr;
		TreeEntry* semi_r = nullptr;
	}

	void on_update();
	void on_draw();

	void draw_damage();

	void load()
	{
		q = plugin_sdk->register_spell(spellslot::q, 0);
		q->set_spell_lock(false);
		w = plugin_sdk->register_spell(spellslot::w, 0);
		e = plugin_sdk->register_spell(spellslot::e, 1100);
		e->set_skillshot(0.25f, 130.0f, 1400.0f, { collisionable_objects::yasuo_wall }, skillshot_type::skillshot_line);
		r = plugin_sdk->register_spell(spellslot::r, 1750);
		r->set_skillshot(0.50f, 160.0f, 2000.0f, { collisionable_objects::yasuo_wall }, skillshot_type::skillshot_line);

		main_tab = menu->create_tab(myhero->get_model(), "god complex");
		main_tab->set_assigned_texture(myhero->get_passive_icon_texture());

		hunt::info = main_tab->add_separator(myhero->get_model() + ".info", "unbind e+r and use semi");
		hunt::drawing = main_tab->add_checkbox(myhero->get_model() + ".drawing", "drawing", true, true);
		hunt::semi_e = main_tab->add_hotkey(myhero->get_model() + ".castE", "e key", TreeHotkeyMode::Hold, 'E', true, true);
		hunt::semi_r = main_tab->add_hotkey(myhero->get_model() + ".castR", "r key", TreeHotkeyMode::Hold, 'R', true, true);

		event_handler<events::on_update>::add_callback(on_update);
		event_handler<events::on_draw>::add_callback(on_draw);
	}

	void unload()
	{
		plugin_sdk->remove_spell(q);
		plugin_sdk->remove_spell(w);
		plugin_sdk->remove_spell(e);
		plugin_sdk->remove_spell(r);

		menu->delete_tab(myhero->get_model());

		event_handler<events::on_update>::remove_handler(on_update);
		event_handler<events::on_draw>::remove_handler(on_draw);
	}

	void on_draw()
	{
		if (hunt::drawing->get_bool() == true) {
			draw_damage();
		}
	}

	void draw_damage() {
		for (auto& target : entitylist->get_enemy_heroes())
		{
			if (target && target->is_valid() && !target->is_dead() && target->is_hpbar_recently_rendered())
			{
				auto damage = e->get_damage(target) * 1.2f + (myhero->get_auto_attack_damage(target) * 5);
				auto bar_pos = target->get_hpbar_pos();

				if (bar_pos.is_valid() && !target->is_dead() && target->is_visible())
				{
					const auto health = target->get_health();

					bar_pos = vector(bar_pos.x + (105 * (health / target->get_max_health())), bar_pos.y -= 10);

					auto damage_size = (105 * (damage / target->get_max_health()));

					if (damage >= health)
					{
						damage_size = (105 * (health / target->get_max_health()));
					}

					if (damage_size > 105)
					{
						damage_size = 105;
					}

					const auto size = vector(bar_pos.x + (damage_size * -1), bar_pos.y + 11);

					draw_manager->add_filled_rect(bar_pos, size, DMG_DRAW_COLOR);
				}
			}
		}
	}

	void on_update()
	{
		if (myhero->is_dead()) {
			return;
		}

		if (hunt::semi_e->get_bool() && e->is_ready())
		{
			if (orbwalker->combo_mode()) {
				auto target = orbwalker->get_target();

				if (target && !target->is_invulnerable() && !target->is_dead()) {
					if (!myhero->is_winding_up()) {
						e->cast(target);
					}
				}
			}
			else {
				auto target = entitylist->get_hovered_object();
				
				if (target && !target->is_dead()) {
					e->cast(target);
				}
			}
		}

		if (hunt::semi_r->get_bool() && r->is_ready())
		{
			if (orbwalker->combo_mode()) {
				auto target = orbwalker->get_target();

				if (target && !target->is_invulnerable() && !target->is_dead()) {
					if (!myhero->is_winding_up()) {
						r->cast(target);
					}
				}
			}
			else {
				auto target = entitylist->get_hovered_object();

				if (target && !target->is_dead()) {
					r->cast(target);
				}
			}
		}

		if (orbwalker->can_move(0.05f)) {
			if (orbwalker->combo_mode()) {
				for (auto& enemy : entitylist->get_enemy_heroes())
				{
					if (enemy->has_buff(buff_hash("TristanaECharge"))) {
						orbwalker->set_orbwalking_target(enemy);
						return;
					}
				}
			}
		}
	}
}