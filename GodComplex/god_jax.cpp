#include "god_jax.h"
#include "../plugin_sdk/plugin_sdk.hpp"
#include <bitset>
#include <iostream>
#include <regex>

namespace god_jax
{
#define RANGE_DRAW_COLOR (D3DCOLOR_ARGB ( 100, 244, 32, 247 ))
#define DMG_DRAW_COLOR (D3DCOLOR_ARGB ( 90, 0, 0, 0 ))

	script_spell* q = nullptr;
	script_spell* w = nullptr;
	script_spell* e = nullptr;
	script_spell* r = nullptr;

	TreeTab* main_tab = nullptr;

	namespace hunt
	{
		TreeEntry* info = nullptr;
		TreeEntry* drawing = nullptr;
		TreeEntry* combo_w = nullptr;
		TreeEntry* semi_q = nullptr;
	}

	void on_update();
	void on_draw();
	void on_after_attack_orbwalker(game_object_script target);

	void draw_damage();

	void load()
	{
		q = plugin_sdk->register_spell(spellslot::q, 700);
		w = plugin_sdk->register_spell(spellslot::w, 0);
		e = plugin_sdk->register_spell(spellslot::e, 0);
		r = plugin_sdk->register_spell(spellslot::r, 0);

		main_tab = menu->create_tab(myhero->get_model(), "god complex");
		main_tab->set_assigned_texture(myhero->get_spell(spellslot::e)->get_icon_texture());

		hunt::info = main_tab->add_separator(myhero->get_model() + ".info", "unbind q and use semi");
		hunt::drawing = main_tab->add_checkbox(myhero->get_model() + ".drawing", "drawing", true, true);
		hunt::combo_w = main_tab->add_checkbox(myhero->get_model() + ".comboW", "w in combo", true, true);
		hunt::semi_q = main_tab->add_hotkey(myhero->get_model() + ".castQ", "q key", TreeHotkeyMode::Hold, 'Q', false, true);

		event_handler<events::on_update>::add_callback(on_update);
		event_handler<events::on_draw>::add_callback(on_draw);
		event_handler<events::on_after_attack_orbwalker>::add_callback(on_after_attack_orbwalker);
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
		event_handler<events::on_after_attack_orbwalker>::remove_handler(on_after_attack_orbwalker);
	}

	void on_draw()
	{
		if (hunt::drawing->get_bool() == true) {
			draw_manager->add_circle(myhero->get_position(), q->range(), RANGE_DRAW_COLOR, 3.0f);
			draw_damage();
		}
	}

	void draw_damage() {
		for (auto& target : entitylist->get_enemy_heroes())
		{
			if (target && target->is_valid() && !target->is_dead() && target->is_hpbar_recently_rendered())
			{
				auto damage = q->get_damage(target) + (myhero->get_auto_attack_damage(target) * 5) + e->get_damage(target) + w->get_damage(target);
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
		if (hunt::semi_q->get_bool() == true) {
			if (orbwalker->combo_mode()) {
				if (myhero->count_enemies_in_range(q->range()) > 0) {
					game_object_script target = entitylist->get_enemy_heroes()[0];
					for (auto& enemy : entitylist->get_enemy_heroes()) {
						if (!enemy->is_dead() && enemy->get_distance(hud->get_hud_input_logic()->get_game_cursor_position()) < target->get_distance(hud->get_hud_input_logic()->get_game_cursor_position())) {
							target = enemy;
						}
					}
					q->cast(target);
				}
				else {
					auto target = entitylist->get_hovered_object();

					if (target && !target->is_dead()) {
						q->cast(target);
					}
				}
			}
			else {
				auto target = entitylist->get_hovered_object();

				if (target && !target->is_dead()) {
					q->cast(target);
				}
			}
		}
	}

	void on_after_attack_orbwalker(game_object_script target)
	{
		if (hunt::combo_w->get_bool() == true && orbwalker->combo_mode()) {
			if (w->is_ready()) {
				w->cast();
			}
		}
	}
}