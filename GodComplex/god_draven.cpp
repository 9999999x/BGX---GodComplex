#include "god_draven.h"
#include "../plugin_sdk/plugin_sdk.hpp"
#include <bitset>
#include <iostream>
#include <regex>

namespace god_draven
{
	struct Machete {
		game_object_script object;
		uint32_t network_id;
		double expire_time;
	};

	std::vector<Machete> machetes;
	int q_stacks = 0;

#define ORB_DRAW_COLOR (D3DCOLOR_ARGB ( 100, 203, 0, 100 ))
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
		TreeEntry* tick = nullptr;
		TreeEntry* catch_mode = nullptr;
	}

	void on_update();
	void on_draw();

	void draw_damage();

	void on_gapcloser(game_object_script sender, antigapcloser::antigapcloser_args* args);
	void on_create_object(game_object_script sender);
	void on_delete_object(game_object_script sender);

	void catch_axes();
	vector orbwalk_pos();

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
		hunt::semi_r = main_tab->add_hotkey(myhero->get_model() + ".castR", "r key", TreeHotkeyMode::Hold, 'Rwv', true, true);
		hunt::tick = main_tab->add_slider(myhero->get_model() + ".tick", "axe catch speed", 6, 3, 12, true);
		hunt::catch_mode = main_tab->add_combobox(myhero->get_model() + ".catchMode", "catch mode", { { "first" , nullptr }, {"latest", nullptr}, }, 0, true);

		event_handler<events::on_update>::add_callback(on_update);
		event_handler<events::on_draw>::add_callback(on_draw);
		event_handler<events::on_create_object>::add_callback(on_create_object);
		event_handler<events::on_delete_object>::add_callback(on_delete_object);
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
		event_handler<events::on_create_object>::remove_handler(on_create_object);
		event_handler<events::on_delete_object>::remove_handler(on_delete_object);
	}

	int get_axes_count() {
		if (myhero->has_buff(buff_hash("DravenSpinning"))) {
			if (myhero->has_buff(buff_hash("DravenSpinningLeft"))) {
				return 2 + machetes.size();
			}
			return 1 + machetes.size();
		}
		return 0 + machetes.size();
	}

	void on_create_object(game_object_script sender) {
		if (sender->get_name().find("Q_reticle_self") != std::string::npos) {
			Machete machete = { sender, sender->get_network_id(), gametime->get_time() + 1.20f };
			machetes.push_back(machete);
		}
	}

	void on_delete_object(game_object_script sender) {
		if (sender->get_name().find("Q_reticle_self") != std::string::npos) {
			machetes.erase(std::remove_if(machetes.begin(), machetes.end(), [sender](Machete x)
				{
					return x.object->get_network_id() == sender->get_network_id();
				}), machetes.end());
		}
	}

	void on_draw()
	{
		if (hunt::drawing->get_bool() == true) {
			draw_manager->add_circle(orbwalk_pos(), 100, ORB_DRAW_COLOR, 2.0f);
			draw_damage();
		}
	}

	void draw_damage() {
		if (r->is_ready())
		{
			for (auto& target : entitylist->get_enemy_heroes())
			{
				if (target && target->is_valid() && !target->is_dead() && target->is_hpbar_recently_rendered())
				{
					auto damage = r->get_damage(target) * 2;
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

						draw_manager->add_filled_rect(bar_pos, size, DMG_DRAW_COLOR, 2.0f);
					}
				}
			}
		}
	}

	int alternator = 0;

	void on_update()
	{
		if (myhero->is_dead()) {
			return;
		}

		if (hunt::semi_e->get_bool() && e->is_ready())
		{
			if (orbwalker->combo_mode()) {
				auto target = orbwalker->get_target();

				if (target) {
					auto pred = e->get_prediction(target);

					if (!myhero->is_winding_up() && pred.collision_objects.empty()) {
						e->cast(target, hit_chance::medium);
					}
				}
				else {
					auto target = target_selector->get_target(e->range(), damage_type::physical);

					if (target) {
						auto pred = e->get_prediction(target);

						if (!myhero->is_winding_up() && pred.collision_objects.empty()) {
							e->cast(target, hit_chance::medium);
						}
					}
				}
			}
			else {
				if (!keyboard_state->is_pressed(keyboard_game::lctrl)) {
					e->cast(hud->get_hud_input_logic()->get_game_cursor_position());
				}
			}
		}

		if (hunt::semi_r->get_bool() && r->is_ready())
		{
			if (!orbwalker->none_mode()) {
				if (orbwalker->combo_mode()) {
					auto target = orbwalker->get_target();

					if (target && !target->is_invulnerable() && !target->is_dead()) {
						auto pred = r->get_prediction(target);

						if (!myhero->is_winding_up() && pred.collision_objects.empty()) {
							r->cast(target, hit_chance::very_high);
						}
					}
					else {
						auto target = target_selector->get_target(r->range(), damage_type::physical);

						if (target && !target->is_invulnerable() && !target->is_dead()) {
							auto pred = r->get_prediction(target);

							if (!myhero->is_winding_up() && pred.collision_objects.empty()) {
								r->cast(target, hit_chance::very_high);
							}
						}
					}
				}
				else {
					if (!keyboard_state->is_pressed(keyboard_game::lctrl)) {
						r->cast(hud->get_hud_input_logic()->get_game_cursor_position());
					}
				}
			}
		}

		if (orbwalker->can_move(0.05f)) {
			if (orbwalker->combo_mode() || orbwalker->last_hit_mode() || orbwalker->mixed_mode() || orbwalker->lane_clear_mode()) {
				auto target = target_selector->get_target(myhero->get_attack_range() + 50, damage_type::physical);

				if (target) {
					if ((myhero->get_auto_attack_damage(target) * 2) > target->get_real_health())
					{
						return;
					}
				}
				if (alternator >= hunt::tick->get_int()) {
					catch_axes();
					alternator = 0;
				}
				else {
					alternator++;
				}
			}
		}
	}

	void catch_axes() {
		myhero->issue_order(orbwalk_pos(), true, false);
	}

	vector orbwalk_pos() {
		if (machetes.size() <= 0) {
			return hud->get_hud_input_logic()->get_game_cursor_position();
		}

		machetes.erase(std::remove_if(machetes.begin(), machetes.end(), [](Machete x)
			{
				return !x.object->is_valid() || x.object->is_dead() || gametime->get_time() > x.expire_time;
			}), machetes.end());

		if (hunt::catch_mode->get_int() != 0) {
			std::sort(machetes.begin(), machetes.end(), [](Machete a, Machete b)
				{
					return a.object->get_position().distance(hud->get_hud_input_logic()->get_game_cursor_position()) < b.object->get_position().distance(myhero->get_position());
				});
		}

		auto machete = machetes.front();

		if (!machetes.empty() && myhero->get_distance(machete.object->get_position()) >= 100) {
			if (machete.object->get_distance(hud->get_hud_input_logic()->get_game_cursor_position()) >= 600) {
				if (machete.object->is_under_enemy_turret()) {
					return hud->get_hud_input_logic()->get_game_cursor_position();
				}
				else {
					return hud->get_hud_input_logic()->get_game_cursor_position();
				}
			}
			else {
				return machete.object->get_position();
			}
		}
		else {
			return hud->get_hud_input_logic()->get_game_cursor_position();
		}
	}
}
