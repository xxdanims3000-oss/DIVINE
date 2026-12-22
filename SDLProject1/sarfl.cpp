#pragma warning(disable : 4244)
#pragma warning(disable : 4267)
#pragma warning(disable : 4804)
#pragma warning(disable : 4551)

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <map>
#include <vector>
#include <algorithm>
#include <functional>
#include <random>
#include "sarfl.h"

SDL_Window* window = nullptr;
SDL_Surface* screenSurface = nullptr;
SDL_Renderer* renderer = nullptr;
MIX_Mixer* mixer = nullptr;

float last_size_multiplier = -0.05f;

#pragma region ARFL
void sarfl_arfl::renderAll() {
	auto [Na, Nb, MouseX, MouseY] = SCore.mouseDown(true);
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderClear(renderer);
	sortVectorByZIndex(texturesToLoad);
	sortVectorByZIndex(frectsToLoad);
	sortVectorByZIndex(containersToLoad);
	bool FRectsLoaded = false;
	for (std::pair<textureStruct, z_layers>& texture : texturesToLoad) {
		if (texture.second != BOTTOM) {
			SDL_FRect* src = (texture.first.src.w == 0 && texture.first.src.h == 0) ? nullptr : &texture.first.src;
			SDL_FRect* dest = (texture.first.dest.w == 0 && texture.first.dest.h == 0) ? nullptr : &texture.first.dest;
			if (highlightsToLoad.find(texture.first.text) != highlightsToLoad.end()) {
				highlightStruct highlight = highlightsToLoad[texture.first.text];
				if (texture.first.flipped) {
					SDL_RenderTextureRotated(renderer, texture.first.text, src, dest, 0, NULL, SDL_FLIP_HORIZONTAL);
					SDL_SetTextureColorMod(highlight.text, highlight.color.r, highlight.color.g, highlight.color.b);
					SDL_RenderTextureRotated(renderer, highlight.text, &highlight.src, &highlight.dest, 0, NULL, SDL_FLIP_HORIZONTAL);
					SDL_SetTextureColorMod(highlight.text, 255, 255, 255);
				}
				else {
					SDL_RenderTexture(renderer, highlight.text, &highlight.src, &highlight.dest);
					SDL_SetTextureColorMod(highlight.text, highlight.color.r, highlight.color.g, highlight.color.b);
					SDL_RenderTexture(renderer, texture.first.text, src, dest);
					SDL_SetTextureColorMod(highlight.text, 255, 255, 255);
				}
			} else if (texture.first.flipped) {
				SDL_RenderTextureRotated(renderer, texture.first.text, src, dest, 0, NULL, SDL_FLIP_HORIZONTAL);
			}
			else {
				SDL_RenderTexture(renderer, texture.first.text, src, dest);
			}
		}
		else {
			SDL_FRect* src = (texture.first.src.w == 0 && texture.first.src.h == 0) ? nullptr : &texture.first.src;
			SDL_FRect* dest = (texture.first.dest.w == 0 && texture.first.dest.h == 0) ? nullptr : &texture.first.dest;
			if (texture.first.flipped) {
				SDL_RenderTextureRotated(renderer, texture.first.text, src, dest, 0, NULL, SDL_FLIP_HORIZONTAL);
			}
			else {
				SDL_RenderTexture(renderer, texture.first.text, src, dest);
			}
			if (!FRectsLoaded) {
				for (std::pair<frectStruct, z_layers>& frect : frectsToLoad) {
					if (frect.second != TOP) {
						SDL_FRect* dest = &frect.first.dest;
						SDL_Color color = frect.first.color;
						SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
						SDL_RenderFillRect(renderer, dest);
					}
				}
				FRectsLoaded = true;
			}
		}
	}
	for (std::pair<frectStruct, z_layers>& frect : frectsToLoad) {
		if (frect.second == TOP) {
			SDL_FRect* dest = &frect.first.dest;
			SDL_Color color = frect.first.color;
			SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
			SDL_RenderFillRect(renderer, dest);
		}
	}
	for (std::pair<s_container*, z_layers>& container : containersToLoad) {
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
		SDL_FRect c_display_dest = container.first->dest;
		if (container.first->anim == EASE) {
			if (container.first->state == OPENING) {
				container.first->size_multiplier += 0.05f;
				c_display_dest.w *= container.first->size_multiplier;
				c_display_dest.h *= container.first->size_multiplier;
			}
			else if (container.first->state == CLOSING) {
				container.first->size_multiplier -= 0.05f;
				c_display_dest.w *= container.first->size_multiplier;
				c_display_dest.h *= container.first->size_multiplier;
			}
			c_display_dest.x = container.first->dest.x + (container.first->dest.w - c_display_dest.w) / 2.0f;
			c_display_dest.y = container.first->dest.y + (container.first->dest.h - c_display_dest.h) / 2.0f;
		}
		else if (container.first->anim == NONE) {
			if (container.first->state == OPENING) {
				container.first->size_multiplier = 1.0f;
			}
			else if (container.first->state == CLOSING) {
				container.first->size_multiplier = 0.0f;
			}
		}
		const SDL_FRect* c_src = (container.first->src.w == 0.0f && container.first->src.h == 0.0f)
			? nullptr
			: &container.first->src;
		if (container.first->renderContainer) {
			SDL_RenderTexture(renderer, container.first->texture, c_src, &c_display_dest);
		}
		for (s_button& button : UIH.buttons) {
			if (button.containerID == container.first->id && button.render) {
				const SDL_FRect* b_src = (button.src.w == 0.0f && button.src.h == 0.0f)
					? NULL
					: &button.src;
				SDL_FRect b_display_dest = button.dest;
				b_display_dest.w *= container.first->size_multiplier;
				b_display_dest.h *= container.first->size_multiplier;
				SDL_FRect b_text_dest = b_display_dest;
				if (button.text) {
					SDL_GetTextureSize(button.t_text, &b_text_dest.w, &b_text_dest.h);
					if (b_text_dest.w > b_display_dest.w) { b_text_dest.w = b_display_dest.w; }
					if (b_text_dest.h > b_display_dest.h) { b_text_dest.h = b_display_dest.h; }
				}
				if (container.first->anim == EASE) {
					float localX = button.dest.x - container.first->dest.x;
					float localY = button.dest.y - container.first->dest.y;
					b_display_dest.x = c_display_dest.x + (localX * container.first->size_multiplier);
					b_display_dest.y = c_display_dest.y + (localY * container.first->size_multiplier);
					b_text_dest.x = c_display_dest.x + (localX * container.first->size_multiplier);
					b_text_dest.y = c_display_dest.y + (localY * container.first->size_multiplier);
				}
				if (button.showBackground) {
						if (button.backgroundColor.a != 0) {
							SDL_SetRenderDrawColor(renderer, button.backgroundColor.r, button.backgroundColor.g, button.backgroundColor.b, button.backgroundColor.a);
							SDL_RenderFillRect(renderer, &b_display_dest);
							SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
						}
				}
				if (button.background != BG_NONE) {
					SDL_Texture* bgText = nullptr;
					SDL_FRect bgDest = {};
					float scale = 1.0f;
					float buttonArea = button.dest.w * button.dest.h;
					switch (button.background) {
						case BG_LONG:
							scale = buttonArea / 20000; // The long textbox is 200 x 100, so 20000 is the area.
							bgText = ARFL.findTextureMemory("Textbox Long");
							scale = std::ceil(scale * 2.0f) * 0.5f;
							bgDest.x = b_text_dest.x + button.bg_x_offset;
							bgDest.y = b_text_dest.y + button.bg_y_offset;
							bgDest.w = (200 * scale) * container.first->size_multiplier;
							bgDest.h = (100 * scale) * container.first->size_multiplier;
							break;
						case BG_SQUARE:
							scale = buttonArea / 2500; // The square textbox is 50 x 50, so 2500 is the area.
							bgText = ARFL.findTextureMemory("Textbox");
							scale = std::ceil(scale * 2.0f) * 0.5f;
							bgDest.x = b_text_dest.x + button.bg_x_offset;
							bgDest.y = b_text_dest.y + button.bg_y_offset;
							bgDest.w = 50 * scale;
							bgDest.h = 50 * scale;
							break;
					}
					SDL_RenderTexture(renderer, bgText, NULL, &bgDest);
				}
				SDL_RenderTexture(renderer, button.t_text, b_src, &b_text_dest);
			}
		}
		for (const s_text& textblock : UIH.texts) {
			if (textblock.containerID == container.first->id && textblock.t_text != nullptr && textblock.render) {
				const SDL_FRect* t_src = (textblock.src.w == 0.0f && textblock.src.h == 0.0f)
										? NULL
										: &textblock.src;
				SDL_FRect t_display_dest = textblock.dest;
				t_display_dest.w *= container.first->size_multiplier;
				t_display_dest.h *= container.first->size_multiplier;
				SDL_GetTextureSize(ARFL.findTextureMemory(ARFL.getTextureName(textblock.t_text)), &t_display_dest.w, &t_display_dest.h);
				if (t_display_dest.w > textblock.dest.w) { t_display_dest.w = textblock.dest.w; }
				if (t_display_dest.h > textblock.dest.h) { t_display_dest.h = textblock.dest.h; }
				if (container.first->anim == EASE) {
					float localX = textblock.dest.x - container.first->dest.x;
					float localY = textblock.dest.y - container.first->dest.y;
					t_display_dest.x = c_display_dest.x + (localX * container.first->size_multiplier);
					t_display_dest.y = c_display_dest.y + (localY * container.first->size_multiplier);
				}
				if (textblock.showBackground) {
					SDL_SetRenderDrawColor(renderer, textblock.backgroundColor.r, textblock.backgroundColor.g, textblock.backgroundColor.b, textblock.backgroundColor.a);
					SDL_RenderFillRect(renderer, &t_display_dest);
					SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
				}
				SDL_RenderTexture(renderer, textblock.t_text, t_src, &t_display_dest);
			}
		}
		if (container.first->size_multiplier >= 1.0f) {
			container.first->size_multiplier = 1.0f;
			container.first->state = OPENED;
		}
		if (container.first->size_multiplier <= 0.0f) {
			container.first->size_multiplier = 0.0f;
			container.first->state = CLOSED;
		}
	}
	for (auto& textblock : textsToLoad) {
		const SDL_FRect* t_src = (textblock.first.src.w == 0.0f && textblock.first.src.h == 0.0f)
			? NULL
			: &textblock.first.src;
		SDL_FRect t_display_dest = textblock.first.dest;
		t_display_dest.x = MouseX.value() + 5;
		t_display_dest.y = MouseY.value() - 10;
		SDL_GetTextureSize(ARFL.findTextureMemory(ARFL.getTextureName(textblock.first.t_text)), &t_display_dest.w, &t_display_dest.h);
		std::cout << "X = " << t_display_dest.x << " Y = " << t_display_dest.y << " W = " << t_display_dest.w << " H = " << t_display_dest.h << std::endl;
		if (t_display_dest.w > textblock.first.dest.w) { t_display_dest.w = textblock.first.dest.w; }
		if (t_display_dest.h > textblock.first.dest.h) { t_display_dest.h = textblock.first.dest.h; }
		t_display_dest.w /= 2;
		t_display_dest.h /= 2;
		if (textblock.first.showBackground) {
			SDL_SetRenderDrawColor(renderer, textblock.first.backgroundColor.r, textblock.first.backgroundColor.g, textblock.first.backgroundColor.b, textblock.first.backgroundColor.a);
			SDL_RenderFillRect(renderer, &t_display_dest);
			SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
		}
	}
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderPresent(renderer);
	texturesToLoad.clear();
	frectsToLoad.clear();
	containersToLoad.clear();
	textsToLoad.clear();
	highlightsToLoad.clear();
	return;
}

void sarfl_arfl::allocateTextureMemory(std::string ref_name, const char* fp, SDL_Texture* texture) {
	SDL_Texture* tex;
	bool replaced = false;
	for (auto& Texture : textures) {
		if (Texture.first == ref_name) {
			replaced = true;
			std::cout << "Texture already exists, replacing instead\n";
			if (texture == nullptr) {

				tex = IMG_LoadTexture(renderer, fp);
				if (!tex) {
					std::cout << "Failed to load: " << fp << " Error: " << SDL_GetError() << std::endl;
				}
			}
			else {
				tex = texture;
			}
			break;
		}
	}
	if (!replaced) {
		if (texture == nullptr) {

			tex = IMG_LoadTexture(renderer, fp);
			if (!tex) {
				std::cout << "Failed to load: " << fp << " Error: " << SDL_GetError() << std::endl;
			}
		}
		else {
			tex = texture;
		}
		textures.insert({ ref_name, tex });
	}
	return;
}

void sarfl_arfl::replaceTextureMemory(std::string ref_name, const char* new_fp, SDL_Texture* new_text) {
	if (textures.find(ref_name) != textures.end()) {

		if (textures[ref_name] != nullptr) {
			SDL_DestroyTexture(textures[ref_name]);
		}

		if (new_text != nullptr) {
			textures[ref_name] = new_text;
		}
		else if (new_fp != nullptr) {
			textures[ref_name] = IMG_LoadTexture(renderer, new_fp);
		}
	}
	return;
}
#pragma endregion

#pragma region UI HANDLER

int sarfl_uihandler::addContainer(SDL_FRect src, SDL_FRect dest, std::vector<std::pair<SDL_FRect, ui_types>> positions, const std::string texture_id, ui_animations anim, bool renderContainer) {
	// create a new container instance for the vector.
	s_container new_container;
	// set values
	new_container.dest = dest;
	new_container.src = src;
	new_container.texture = ARFL.findTextureMemory(texture_id);
	new_container.id = containers.size();
	new_container.anim = anim;
	new_container.size_multiplier = 0.0f;
	new_container.renderContainer = renderContainer;
	int last_id = 0;
	for (auto& position : positions) {
		// find the next idea for a position ID and add the new position
		new_container.available_positions.insert({ last_id, position });
		last_id++;
	}
	containers.push_back(new_container);
	// return the ID so later the scripts know what container ID is the one they want to add an UI element to
	return new_container.id;
}

int sarfl_uihandler::addButton(s_button temp_struct, int container_id, int wanted_pos_id) {
	// create a new button instance so we can change values for a more accurate button design for the buttons vector
	s_button new_button = temp_struct;
	// get a container instance so we can get the necessary information for the button
	s_container wanted_cont = {};
	// find container
	for (auto& container : containers) {
		if (container.id == container_id) {
			wanted_cont = container;
			new_button.containerID = container.id;
			break;
		}
	}
	// this checks if the container wasn't found
	if (wanted_cont.dest.h == 0) {
		std::cout << "ERROR: CONTAINER DOES NOT EXIST!\n";
		return -1;
	}
	// create a new dest FRect so the button can be in the correct position on render
	SDL_FRect new_dest = new_button.dest;
	// !IMPORTANT! make sure the container actually has a valid position!
	if (wanted_cont.available_positions.find(wanted_pos_id) != wanted_cont.available_positions.end()) {
		// make sure the position does support buttons
		if (wanted_cont.available_positions[wanted_pos_id].second != BUTTON) {
			std::cout << "ERROR: POSITION IS NOT CORRECT!";
			return -1;
		}
		// set x and y values to the position's x and y values.
		SDL_FRect pos = wanted_cont.available_positions[wanted_pos_id].first;
		new_dest.x = pos.x;
		new_dest.y = pos.y;
		new_dest.w = pos.w;
		new_dest.h = pos.h;

		new_button.personalID = buttons.size();
	}
	else {
		// we cannot make a button if it does not have a position
		return -1;
	}
	new_button.dest = new_dest;
	buttons.push_back(new_button);
	return new_button.personalID;
}

int sarfl_uihandler::addText(s_text temp_text, int container_id, int wanted_pos_id, bool free_float) {
	// create a new text instance so we can change values for a more accurate text design for the text vector
	s_text new_text = temp_text;
	if (!free_float) {
		// get a container instance so we can get the necessary information for the text
		s_container wanted_cont = {};
		// find container
		for (auto& container : containers) {
			if (container.id == container_id) {
				wanted_cont = container;
				new_text.containerID = container.id;
				break;
			}
		}
		// this checks if the container wasn't found
		if (wanted_cont.dest.h == 0) {
			std::cout << "ERROR: CONTAINER DOES NOT EXIST!\n";
			return -1;
		}
		// create a new dest FRect so the text can be in the correct position on render
		SDL_FRect new_dest = new_text.dest;
		// !IMPORTANT! make sure the container actually has a valid position!
		if (wanted_cont.available_positions.find(wanted_pos_id) != wanted_cont.available_positions.end()) {
			// make sure the position does support texts
			if (wanted_cont.available_positions[wanted_pos_id].second != TEXT) {
				std::cout << "ERROR: POSITION IS NOT CORRECT!";
				return -1;
			}
			// set x and y values to the position's x and y values.
			SDL_FRect pos = wanted_cont.available_positions[wanted_pos_id].first;
			new_dest.x = pos.x;
			new_dest.y = pos.y;
			new_dest.w = pos.w;
			new_dest.h = pos.h;
		}
		else {
			// we cannot make a text if it does not have a position
			return -1;
		}
		new_text.dest = new_dest;
	}
	new_text.personalID = texts.size();
	texts.push_back(new_text);
	return new_text.personalID;
}

#pragma endregion

#pragma region SOUND HANDLER
std::vector<MIX_Track*> tracks;
MIX_Track* music;
std::map<int, MIX_Audio*> audios;
std::map<int, MIX_Audio*> songs;
float music_cooldown = 6.0f;
float music_cooldown_timer = 0.0f;

void sarfl_SoundHandler::setup() {
	// use the audios map to add your sounds, giving each a unique ID
	audios.insert({ 1, MIX_LoadAudio(mixer, "assets/audio/sounds/EnemyDamage.ogg", false) });
	audios.insert({ 2, MIX_LoadAudio(mixer, "assets/audio/sounds/JumpSound.ogg", false) });
	audios.insert({ 3, MIX_LoadAudio(mixer, "assets/audio/sounds/RockapillerHurt1.ogg", false) });
	audios.insert({ 4, MIX_LoadAudio(mixer, "assets/audio/sounds/RockapillerHurt2.ogg", false) });
	audios.insert({ 5, MIX_LoadAudio(mixer, "assets/audio/sounds/DeathStalkerHurt.ogg", false) });
	audios.insert({ 6, MIX_LoadAudio(mixer, "assets/audio/sounds/OreCrumble.ogg", false) });
	audios.insert({ 7, MIX_LoadAudio(mixer, "assets/audio/sounds/CoinPickUp.ogg", false) });
	audios.insert({ 8, MIX_LoadAudio(mixer, "assets/audio/sounds/DSSA1.ogg", false) });
	songs.insert({ 1, MIX_LoadAudio(mixer, "assets/audio/music/DIVINE 1 - Ominous Machine.ogg", false) });
}

void playMusic(int musicID, float gain) {
	MIX_Track* track = MIX_CreateTrack(mixer);
	MIX_SetTrackAudio(track, songs[musicID]);
	MIX_SetTrackGain(track, gain);
	MIX_PlayTrack(track, 0);
	music = track;
}

void sarfl_SoundHandler::handleMusic() {
	if (!music_playing) {
		if (music_cooldown_timer >= music_cooldown) {
			music_playing = true;
			int musicID = SARFL_tools::generateRand(0, songs.size());
			playMusic(musicID, 1.0f * SARFL_globals::volumeMultiplier);
		}
		else {
			music_cooldown_timer += delta_time;
		}
	}
}

void sarfl_SoundHandler::playSFX(int audioID, float gain) {
	MIX_Track* track = MIX_CreateTrack(mixer);
	MIX_SetTrackAudio(track, audios[audioID]);
	MIX_SetTrackGain(track, gain);
	MIX_PlayTrack(track, 0);
	tracks.push_back(track);
}

void sarfl_SoundHandler::updateTracks() {
	for (size_t i = 0; i < tracks.size(); ) {
		MIX_Track* t = tracks[i];
		if (!MIX_TrackPlaying(t)) {
			MIX_DestroyTrack(t);
			tracks.erase(tracks.begin() + i);
		} else {
			++i;
		}
	}
	if (!MIX_TrackPlaying(music)) {
		MIX_DestroyTrack(music);
		music = nullptr;
		music_playing = false;
	}
}

void sarfl_SoundHandler::close() {
	for (const auto& pair : audios) {
		MIX_DestroyAudio(pair.second);
	}
	audios.clear();

	for (MIX_Track* track : tracks) {
		MIX_DestroyTrack(track);
	}
	tracks.clear();

	if (music_playing && music) {
		MIX_DestroyTrack(music);
		music = nullptr;
		music_playing = false;
	}
}
#pragma endregion

#pragma region PARTICLE SYSTEM
void sarfl_particlesys::UpdateParticlePositions() {
	for (size_t i = 0; i < particles.size();) {
		particle_struct* particle = &particles[i];
		particle->lifetimer += 6.0 * delta_time;
		if (particle->destination.h == 0) {
			if (particle->changePosition) {
				switch (particle->pos_direction) {
					case UP:
						particle->destination.y = particle->dest.y - SARFL_tools::generateRand(0.0f, particle->pos_spread_y);
						particle->destination.x = particle->dest.x + SARFL_tools::generateRand(-particle->pos_spread_x, particle->pos_spread_x);
						break;
					case DOWN:
						particle->destination.y = particle->dest.y + SARFL_tools::generateRand(0.0f, particle->pos_spread_y);
						particle->destination.x = particle->dest.x + SARFL_tools::generateRand(-particle->pos_spread_x, particle->pos_spread_x);
						break;
					case LEFT:
						particle->destination.x = particle->dest.x - SARFL_tools::generateRand(0.0f, particle->pos_spread_x);
						particle->destination.y = particle->dest.y + SARFL_tools::generateRand(-particle->pos_spread_y, particle->pos_spread_y);
						break;
					case RIGHT:
						particle->destination.x = particle->dest.x + SARFL_tools::generateRand(0.0f, particle->pos_spread_x);
						particle->destination.y = particle->dest.y + SARFL_tools::generateRand(-particle->pos_spread_y, particle->pos_spread_y);
						break;
					case TOPLEFT:
						particle->destination.x = particle->dest.x - SARFL_tools::generateRand(0.0f, particle->pos_spread_x);
						particle->destination.y = particle->dest.y - SARFL_tools::generateRand(0.0f, particle->pos_spread_y);
						break;
					case TOPRIGHT:
						particle->destination.x = particle->dest.x + SARFL_tools::generateRand(0.0f, particle->pos_spread_x);
						particle->destination.y = particle->dest.y - SARFL_tools::generateRand(0.0f, particle->pos_spread_y);
						break;
					case BOTTOMLEFT:
						particle->destination.x = particle->dest.x - SARFL_tools::generateRand(0.0f, particle->pos_spread_x);
						particle->destination.y = particle->dest.y + SARFL_tools::generateRand(0.0f, particle->pos_spread_y);
						break;
					case BOTTOMRIGHT:
						particle->destination.x = particle->dest.x + SARFL_tools::generateRand(0.0f, particle->pos_spread_x);
						particle->destination.y = particle->dest.y + SARFL_tools::generateRand(0.0f, particle->pos_spread_y);
						break;
					case ALLAROUND:
						particle->destination.x = particle->dest.x + SARFL_tools::generateRand(-particle->pos_spread_x, particle->pos_spread_x);
						particle->destination.y = particle->dest.y + SARFL_tools::generateRand(-particle->pos_spread_y, particle->pos_spread_y);
						break;
				}
			}
			if (particle->changeShape) {
				particle->destination.h = particle->dest.h + SARFL_tools::generateRand(-particle->shape_spread_h, particle->shape_spread_h);
				particle->destination.w = particle->dest.w + SARFL_tools::generateRand(-particle->shape_spread_w, particle->shape_spread_w);
			}
		}
		float delta_speed = particle->speed * delta_time * 60;
		if (particle->dest.x > particle->destination.x) {
			particle->dest.x -= delta_speed;
		}
		if (particle->dest.x < particle->destination.x) {
			particle->dest.x += delta_speed;
		}
		if (particle->dest.y > particle->destination.y) {
			particle->dest.y -= delta_speed;
		}
		if (particle->dest.y < particle->destination.y) {
			particle->dest.y += delta_speed;
		}
		if (particle->dest.h > particle->destination.h) {
			particle->dest.h -= delta_speed;
		}
		if (particle->dest.h < particle->destination.h) {
			particle->dest.h += delta_speed;
		}
		if (particle->dest.w > particle->destination.w) {
			particle->dest.w -= delta_speed;
		}
		if (particle->dest.w < particle->destination.w) {
			particle->dest.w += delta_speed;
		}
		if (particle->texture == nullptr) {
			ARFL.addFRectToRenderList(particle->dest, particle->color, BOTTOM);
		}
		else {
			ARFL.addTextureToRenderList({ particle->texture, particle->dest, particle->src, false }, BOTTOM);
		}
		if (particle->lifetimer >= particle->lifetime) {
			particles.erase(particles.begin() + i);
		}
		else {
			++i;
		}
	}
	return;
}
void sarfl_particlesys::addParticles(s_particle_base ParticleBlueprint) {
	int spawnNumber = SARFL_tools::generateRand(ParticleBlueprint.minimum, ParticleBlueprint.density);
	for (int i = 0; i < spawnNumber; i++) {
		particles.push_back(ParticleBlueprint.base);
	}
}
#pragma endregion

#pragma region CORE

bool sarfl_core::init() {
	SDL_SetHint(SDL_HINT_WINDOWS_USE_D3D9EX, "1");
	// Comment out any libraries you don't have
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD) < 0) {
		SDL_Log("ERROR! AN ISSUE WITH INITIALIZATION HAS OCCURED!");
		return false;
	}

	if (TTF_Init() < 0) {
		std::cout << "AN ERROR WITH TTF INITIALIZATION HAS OCCURED!\n";
		return false;
	}

	if (!SDL_CreateWindowAndRenderer("The Masked Warrior", SCREENWIDTH, SCREENHEIGHT, 0, &window, &renderer)) {
		SDL_Quit;
	}

	if (!MIX_Init()) {
		std::cout << "An error occured whilst initializing Mixer!";
		return false;
	}

	if (window == nullptr) {
		SDL_Log("ERROR! AN ISSUE WITH CREATING THE WINDOW HAS OCCURED!");
		return false;
	}
	screenSurface = SDL_GetWindowSurface(window);

	font = TTF_OpenFont("Assets/Fonts/Monas-BLBW8.ttf", 24);
	if (!font) {
		std::cout << "ERROR LOADING FONT!";
		return false;
	}

	int drawW, drawH;
	SDL_GetRenderOutputSize(renderer, &drawW, &drawH);
	SDL_Log("Renderer output size: %d x %d", drawW, drawH);
	SDL_SetRenderVSync(renderer, 1);
	SDL_SetWindowFullscreen(window, true);
	SDL_SetRenderLogicalPresentation(renderer, drawW, drawH, SDL_LOGICAL_PRESENTATION_LETTERBOX);
	mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
	SH.setup();
	return true;
}
#pragma endregion