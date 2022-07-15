#include "god_kindred.h"
#include "../plugin_sdk/plugin_sdk.hpp"
#include <bitset>
#include <iostream>
#include <regex>

namespace god_kindred
{
#define RANGE_DRAW_COLOR (D3DCOLOR_ARGB ( 100, 244, 32, 247 ))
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
		TreeEntry* combo_q = nullptr;
	}

	void on_update();
	void on_draw();
	void on_after_attack_orbwalker(game_object_script target);

	void draw_damage();

	void load()
	{
		q = plugin_sdk->register_spell(spellslot::q, 340);
		e = plugin_sdk->register_spell(spellslot::e, myhero->get_attack_range());

		main_tab = menu->create_tab(myhero->get_model(), "god complex");
		main_tab->set_assigned_texture(myhero->get_spell(spellslot::e)->get_icon_texture());

		hunt::info = main_tab->add_separator(myhero->get_model() + ".info", "unbind e and use semi");
		hunt::drawing = main_tab->add_checkbox(myhero->get_model() + ".drawing", "drawing", true, true);
		hunt::combo_q = main_tab->add_checkbox(myhero->get_model() + ".comboQ", "q in combo", false, true);
		hunt::semi_e = main_tab->add_hotkey(myhero->get_model() + ".castE", "e key", TreeHotkeyMode::Hold, 'E', false, true);

		event_handler<events::on_update>::add_callback(on_update);
		event_handler<events::on_draw>::add_callback(on_draw);
		event_handler<events::on_after_attack_orbwalker>::add_callback(on_after_attack_orbwalker);
	}

	void unload()
	{
		event_handler<events::on_update>::remove_handler(on_update);
		event_handler<events::on_draw>::remove_handler(on_draw);
		event_handler<events::on_after_attack_orbwalker>::remove_handler(on_after_attack_orbwalker);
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
				auto damage = q->get_damage(target) + (myhero->get_auto_attack_damage(target) * 3) + e->get_damage(target);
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
	}

	void on_after_attack_orbwalker(game_object_script target)
	{
		if (hunt::combo_q->get_bool() == true && orbwalker->combo_mode()) {
			if (q->is_ready()) {
				q->cast(hud->get_hud_input_logic()->get_game_cursor_position());
			}
		}
	}
}