#define _USE_MATH_DEFINES
#include<math.h>
#include<stdio.h>
#include<string.h>

extern "C" {
#include"./SDL2-2.0.10/include/SDL.h"
#include"./SDL2-2.0.10/include/SDL_main.h"
}

#define SCREEN_WIDTH	800
#define SCREEN_HEIGHT	640
#define SPRITE_SIZE		32
#define ROWS			20
#define COLUMNS			25
#define TILE_SIZE		32
#define MARIO_Y_SPEED	4.0
#define MARIO_X_SPEED	14.0
#define ANIMATION_DELAY 75
#define ACCELERATION	2
#define BARRELS_AMOUNT  5
#define COIN_AMOUNT		4


struct Sprite {
	float x, y;
	float xSpeed, ySpeed;
	bool isJumping;
};

struct Game {
	int currentMap;
	float time, score;
	int hearts, continueGame, win;
	int t1, t2, frames;
	double delta, worldTime, fpsTimer, fps, currentTime;
	bool death;

};

struct Barrel {
	float x;
	float y;
	float xSpeed;
	float ySpeed;
	bool Active;
};

struct Coin {
	float x, y;
	bool Active;
};



void DrawString(SDL_Surface* screen, int x, int y, const char* text,
	SDL_Surface* charset) {
	int px, py, c;
	SDL_Rect s, d;
	s.w = 8;
	s.h = 8;
	d.w = 8;
	d.h = 8;
	while (*text) {
		c = *text & 255;
		px = (c % 16) * 8;
		py = (c / 16) * 8;
		s.x = px;
		s.y = py;
		d.x = x;
		d.y = y;
		SDL_BlitSurface(charset, &s, screen, &d);
		x += 8;
		text++;
	};
};


// narysowanie na ekranie screen powierzchni sprite w punkcie (x, y)
// (x, y) to punkt úrodka obrazka sprite na ekranie
// draw a surface sprite on a surface screen in point (x, y)
// (x, y) is the center of sprite on screen
void DrawSurface(SDL_Surface* screen, SDL_Surface* sprite, int x, int y) {
	SDL_Rect dest;
	dest.x = x - sprite->w / 2;
	dest.y = y - sprite->h / 2;
	dest.w = sprite->w;
	dest.h = sprite->h;
	SDL_BlitSurface(sprite, NULL, screen, &dest);
};


// rysowanie pojedynczego pixela
// draw a single pixel
void DrawPixel(SDL_Surface* surface, int x, int y, Uint32 color) {
	int bpp = surface->format->BytesPerPixel;
	Uint8* p = (Uint8*)surface->pixels + y * surface->pitch + x * bpp;
	*(Uint32*)p = color;
};


// rysowanie linii o d≥ugoúci l w pionie (gdy dx = 0, dy = 1) 
// bπdü poziomie (gdy dx = 1, dy = 0)
// draw a vertical (when dx = 0, dy = 1) or horizontal (when dx = 1, dy = 0) line
void DrawLine(SDL_Surface* screen, int x, int y, int l, int dx, int dy, Uint32 color) {
	for (int i = 0; i < l; i++) {
		DrawPixel(screen, x, y, color);
		x += dx;
		y += dy;
	};
};


// rysowanie prostokπta o d≥ugoúci bokÛw l i k
// draw a rectangle of size l by k
void DrawRectangle(SDL_Surface* screen, int x, int y, int l, int k,
	Uint32 outlineColor, Uint32 fillColor) {
	int i;
	DrawLine(screen, x, y, k, 0, 1, outlineColor);
	DrawLine(screen, x + l - 1, y, k, 0, 1, outlineColor);
	DrawLine(screen, x, y, l, 1, 0, outlineColor);
	DrawLine(screen, x, y + k - 1, l, 1, 0, outlineColor);
	for (i = y + 1; i < y + k - 1; i++)
		DrawLine(screen, x + 1, i, l - 2, 1, 0, fillColor);
};

SDL_Texture* loadTexture(SDL_Renderer* renderer, const char* filePath) {
	SDL_Surface* surface(SDL_LoadBMP(filePath));
	if (surface) {
		SDL_Texture* texture(SDL_CreateTextureFromSurface(renderer, surface));
		if (texture) {
			printf("Texture loaded successfully: %s\n", filePath);
			return texture;
		}
		printf("Failed to create texture: %s\n", filePath);
		return nullptr;
	}
	printf("Cannot find texture file: %s\n", filePath);
	return nullptr;
};

void DrawBarrels(int map[ROWS][COLUMNS], SDL_Renderer* renderer, SDL_Texture* barrelTexture, struct Barrel* barrel, SDL_Rect* bSrc) {
	static Uint32 lastFrameTime = 0;  // czas ostatniej zmiany klatki
	Uint32 currentTime = SDL_GetTicks();  // aktualny czas

	for (int i = 0; i < BARRELS_AMOUNT; i++) {
		SDL_Rect dstRect = { barrel[i].x, barrel[i].y, 24, 24 };
		if (currentTime - lastFrameTime > ANIMATION_DELAY) {
			if (bSrc->x == 0) {
				bSrc->x = 24;
			}
			else if (bSrc->x == 24) {
				bSrc->x = 48;
			}
			else if (bSrc->x == 48) {
				bSrc->x = 72;
			}
			else {
				bSrc->x = 0;
			}

			lastFrameTime = currentTime;
		}
		SDL_Rect srcRect = { bSrc->x, 0, 24, 24 };
		SDL_RenderCopy(renderer, barrelTexture, &srcRect, &dstRect);
	}

	for (int i = 0; i < 2; i++) {
		for (int j = 0; j < 2; j++) {
			SDL_Rect dstRect = { 0 + j * 24, 200 - i * 24, 24, 24 };
			SDL_Rect srcRect = { 0, 0, 24, 24 };
			SDL_RenderCopy(renderer, barrelTexture, &srcRect, &dstRect);
		}

	}
}


void DrawMario(SDL_Renderer* renderer, SDL_Texture* spriteTexture, struct Sprite* mario, SDL_Rect* rcSrc) {
	SDL_Rect dstRect = { mario->x, mario->y, SPRITE_SIZE, SPRITE_SIZE };
	SDL_RenderCopy(renderer, spriteTexture, rcSrc, &dstRect);

}

void drawInfo(SDL_Surface* screen, SDL_Surface* charset, struct Game* currentGame, SDL_Renderer* renderer) {
	char text[128];
	int czarny = SDL_MapRGB(screen->format, 0x00, 0x00, 0x00);
	int zielony = SDL_MapRGB(screen->format, 0x00, 0xFF, 0x00);
	int czerwony = SDL_MapRGB(screen->format, 0xFF, 0x00, 0x00);
	int niebieski = SDL_MapRGB(screen->format, 0x11, 0x11, 0xCC);
	SDL_FillRect(screen, NULL, czarny);

	DrawRectangle(screen, 4, 4, SCREEN_WIDTH - 8, 36, czerwony, niebieski);

	sprintf(text, "Score= %.0f  time = %.1lf s  %.0lf fps", currentGame->score, currentGame->worldTime, currentGame->fps);
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, 10, text, charset);

	sprintf(text, "Esc - wyjscie, n - nowa gra, 1 - lvl1, 2- lvl2, 3- lvl3");
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, 26, text, charset);
}

void drawMonke(SDL_Renderer* renderer, SDL_Texture* monkeTexture, SDL_Rect* mSrc) {
	static Uint32 lastFrameTime = 0;  // czas ostatniej zmiany klatki
	Uint32 currentTime = SDL_GetTicks();  // aktualny czas

	SDL_Rect dstRect = { 50, 190, 46, 34 };
	if (currentTime - lastFrameTime > ANIMATION_DELAY * 5.5) {
		if (mSrc->x == 0) {
			mSrc->x = 46;
		}
		else if (mSrc->x == 46) {
			mSrc->x = 92;
		}
		else
			mSrc->x = 0;

		lastFrameTime = currentTime;
	}
	SDL_Rect srcRect = { mSrc->x, 0, 46, 34 };
	SDL_RenderCopy(renderer, monkeTexture, &srcRect, &dstRect);
}

void drawPauline(SDL_Renderer* renderer, SDL_Texture* additionalsTexture) {
	SDL_Rect dstRect = { 350, 100, 15, 22 };
	SDL_Rect srcRect = { 0, 0, 15, 22 };
	SDL_RenderCopy(renderer, additionalsTexture, &srcRect, &dstRect);
}

void drawHearts(SDL_Renderer* renderer, SDL_Texture* additionalsTexture, struct Game* currentGame) {
	for (int i = 0; i < currentGame->hearts; i++) {
		SDL_Rect dstRect = { 720 + i * 18, 40, 18, 22 };
		SDL_Rect srcRect = { 21,0, 18, 22 };
		SDL_RenderCopy(renderer, additionalsTexture, &srcRect, &dstRect);
	}
}

void DrawMap(int map[ROWS][COLUMNS], SDL_Renderer* renderer, SDL_Texture* texture) {
	for (int i = 0; i < ROWS; ++i) {
		for (int j = 0; j < COLUMNS; ++j) {
			if (map[i][j] == 1) {
				SDL_Rect dstRect = { j * 32, i * 32, 32, 32 };
				SDL_Rect srcRect = { 0, 0, 32, 32 };
				SDL_RenderCopy(renderer, texture, &srcRect, &dstRect);
			}
			else if (map[i][j] == 2) {
				SDL_Rect dstRect = { j * 32, i * 32, 32, 32 };
				SDL_Rect srcRect = { 32, 0, 32, 32 };
				SDL_RenderCopy(renderer, texture, &srcRect, &dstRect);
			}
		}
	}
};

void drawCoins(struct Coin* coin, struct Sprite* mario, SDL_Renderer* renderer, SDL_Texture* additionalsTexture, struct Game* currentGame) {
	int maxX = 16;
	int maxY = 4;
	static int duration = 0;

	for (int i = 0; i < COIN_AMOUNT; i++) {
		if (coin[i].Active == true) {
			SDL_Rect dstRect = { coin[i].x, coin[i].y, 16, 22 };
			SDL_Rect srcRect = { 120,0, 16, 22 };
			SDL_RenderCopy(renderer, additionalsTexture, &srcRect, &dstRect);
			if (mario->x >= coin[i].x - maxX && mario->x <= coin[i].x + maxX && mario->y >= coin[i].y - maxY && mario->y <= coin[i].y + maxY) {
				coin[i].Active = false;
				currentGame->score += 200;
				duration = 200;
			}
		}
	}
	if (duration > 0) {
		SDL_Rect dstRect = { mario->x + 10, mario->y - 30, 15, 22 };
		SDL_Rect srcRect = { 60,0, 15, 22 };
		SDL_RenderCopy(renderer, additionalsTexture, &srcRect, &dstRect);
		duration--;
	}
}


void drawGame(SDL_Surface* screen, SDL_Surface* charset, struct Sprite* mario, struct Barrel* barrel, struct Game* currentGame, struct Coin* coin, SDL_Renderer* renderer, SDL_Texture* scrtex, SDL_Texture* spriteTexture, SDL_Texture* texture, SDL_Texture* barrelTexture, SDL_Texture* monkeTexture, SDL_Texture* additionalsTexture, SDL_Rect* rcSrc, int map[ROWS][COLUMNS], SDL_Rect* bSrc, SDL_Rect* mSrc) {
	SDL_RenderClear(renderer);
	drawInfo(screen, charset, currentGame, renderer);
	SDL_UpdateTexture(scrtex, NULL, screen->pixels, screen->pitch);
	SDL_RenderCopy(renderer, scrtex, NULL, NULL);

	DrawMap(map, renderer, texture);
	drawCoins(coin, mario, renderer, additionalsTexture, currentGame);
	drawHearts(renderer, additionalsTexture, currentGame);
	drawMonke(renderer, monkeTexture, mSrc);
	drawPauline(renderer, additionalsTexture);
	DrawBarrels(map, renderer, barrelTexture, barrel, bSrc);
	DrawMario(renderer, spriteTexture, mario, rcSrc);

	SDL_RenderPresent(renderer);
}


void moveBarrels(struct Barrel* barrel, struct Game* currentGame, int map[ROWS][COLUMNS]) {
	for (int i = 0; i < BARRELS_AMOUNT; ++i) {

		if (barrel[i].Active == true) {
			int row = barrel[i].y / TILE_SIZE;
			int col;
			if (barrel[i].y > 400) {
				col = (barrel[i].x + 24) / TILE_SIZE;
			}
			else {
				col = (barrel[i].x - 4) / TILE_SIZE;
			}

			if (barrel[i].y > 300) {
				if (i < BARRELS_AMOUNT) {
					barrel[i + 1].Active = true;
				}

			}

			if (map[row + 2][col] == 2) {
				barrel[i].y += barrel[i].ySpeed * currentGame->delta;
			}
			else if (map[row + 1][col] == 2) {
				barrel[i].y += barrel[i].ySpeed * currentGame->delta;
			}
			else if (map[row + 1][col] == 1) {
				barrel[i].y = row * TILE_SIZE + 8;
				if (barrel[i].y < 400) {
					barrel[i].x += barrel[i].xSpeed * currentGame->delta;
				}
				else if (barrel[i].y < 500) {
					barrel[i].x -= barrel[i].xSpeed * currentGame->delta;
				}
				else if (barrel[i].y < 800) {
					barrel[i].x += barrel[i].xSpeed * currentGame->delta;
				}
			}

			if (barrel[i].x < 0) {
				barrel[i].x = 20;
				barrel[i].y = 200;
			}
			else if (barrel[i].x > SCREEN_WIDTH - 24) {
				barrel[i].x = 20;
				barrel[i].y = 200;
			}
		}
	}
}


int CheckPlatform(struct Sprite* mario, int map[ROWS][COLUMNS]) {
	// Sprawdzanie, czy Mario jest na platformie
	int row = mario->y / TILE_SIZE + 1;
	int col = (mario->x + SPRITE_SIZE / 2) / TILE_SIZE;
	if (map[row][col] == 1) {
		return 1;
	}
	else if (map[row - 1][col] == 1) {
		return 0;
	}
	else return 0;
};


int CheckLadderUp(struct Sprite* mario, int map[ROWS][COLUMNS]) {
	int row = (mario->y / TILE_SIZE);
	int col = (mario->x + SPRITE_SIZE / 2) / TILE_SIZE;

	if (row >= 0 && row < ROWS && col >= 0 && col < COLUMNS) {
		if (map[row][col] == 2) {
			// Mario jest na drabince
			return 1;
		}
		else if (map[row][col] == 1) {
			// Mario jest w platformie
			return 1;
		}
		else if (map[row][col] == 1 && map[row - 1][col] == 1) {
			return 1;
		}
		else if (row - 1 >= 0 && map[row + 1][col] == 0) {
			return 0;
		}
		else if (map[row + 2][col] == 2 && map[row + 1][col] != 0 && (int)mario->y % TILE_SIZE > (MARIO_Y_SPEED / 2)) {

			return 1;
		}
	}
	return 0;
}

int CheckLadderDown(struct Sprite* mario, int map[ROWS][COLUMNS]) {
	int row = mario->y / TILE_SIZE;
	int col = (mario->x + SPRITE_SIZE / 2) / TILE_SIZE;

	if (row >= 0 && row < ROWS && col >= 0 && col < COLUMNS) {
		if (map[row][col] == 2 && map[row + 1][col] != 1) {
			// Mario jest na drabince
			return 1;
		}
		else if (map[row][col] == 0 && map[row + 2][col] == 2) {
			//mario jest na platformie, a pod platformπ jest drabinka
			return 1;
		}
		else if (map[row][col] == 1) {
			//mario jest w platformie
			return 1;
		}
		else if (row + 1 < ROWS && map[row + 1][col] == 1 && map[row][col] == 0) {
			// Mario jest nad drabinkπ i nie ma platformy pod niπ
			return 0;
		}
	}

	return 0;
}

int CheckJump(struct Sprite* mario, int map[ROWS][COLUMNS]) {
	int row = mario->y / TILE_SIZE;
	int col = (mario->x + SPRITE_SIZE / 2) / TILE_SIZE;

	if (row >= 0 && row < ROWS && col >= 0 && col < COLUMNS) {
		if (map[row - 1][col] == 1) {
			return 0;
		}
		else if (map[row - 1][col] == 0) {
			return 1;
		}
	}
	return 0;
};

void LoadMap(const char* filename, int map[ROWS][COLUMNS]) {
	FILE* fp;
	fp = fopen(filename, "r");
	if (fp == NULL) {
		printf("Error opening file %s\n", filename);
		return;
	}

	for (int i = 0; i < ROWS; ++i) {
		for (int j = 0; j < COLUMNS; ++j) {
			if (fscanf(fp, "%1d", &map[i][j]) != 1) {
				printf("Error reading from file %s\n", filename);
				fclose(fp);
				return;
			}
		}
	}
	printf("Succesfully loaded %s\n", filename);
	fclose(fp);
}



void initBarrels(struct Barrel* barrel) {
	for (int i = 0; i < BARRELS_AMOUNT; ++i) {
		barrel[i].x = 20;
		barrel[i].y = 200;
		barrel[i].xSpeed = 180;
		barrel[i].ySpeed = 120;
		barrel[i].Active = false;
	}
	barrel[0].Active = true;
}

void initCoins(struct Coin* coin) {
	for (int i = 0; i < COIN_AMOUNT; i++) {
		coin[i].x = (390 + 250 * i) % 800;
		coin[i].y = 580 - 128 * i;
		coin[i].Active = true;
	}
}

void CheckCollision(struct Sprite* mario, struct Barrel* barrel, struct Game* currentGame, SDL_Renderer* renderer, SDL_Texture* additionalsTexture) {
	int maxX = 12;
	int maxY = 12;
	static int alreadyScored[BARRELS_AMOUNT] = { 0 };
	static int duration = 0;

	for (int i = 0; i < BARRELS_AMOUNT; i++) {
		if (mario->x >= barrel[i].x - maxX && mario->x <= barrel[i].x + maxX && mario->y >= barrel[i].y - maxY && mario->y <= barrel[i].y + maxY) {
			mario->x = 50; // poczπtkowa pozycja x
			mario->y = SCREEN_HEIGHT - 2 * SPRITE_SIZE; // poczπtkowa pozycja y
			currentGame->hearts -= 1;
			currentGame->death = true;
			currentGame->currentTime = currentGame->worldTime;
			currentGame->continueGame = 0;
		}
		else if (!alreadyScored[i] && mario->x >= barrel[i].x - 12 && mario->x <= barrel[i].x + 12 && mario->y + SPRITE_SIZE <= barrel[i].y && mario->y + 1.5 * SPRITE_SIZE >= barrel[i].y) {
			currentGame->score += 300;
			duration = 200;
			alreadyScored[i] = 1;
		}
	}

	if (duration > 0) {
		SDL_Rect dstRect = { mario->x + 10, mario->y - 30, 15, 22 };
		SDL_Rect srcRect = { 75,0, 15, 22 };
		SDL_RenderCopy(renderer, additionalsTexture, &srcRect, &dstRect);
		SDL_RenderPresent(renderer);
		duration--;
	}
}

void updateTime(struct Game* currentGame) {
	currentGame->t2 = SDL_GetTicks();
	currentGame->delta = (currentGame->t2 - currentGame->t1) * 0.001; // w tym momencie t2-t1 to czas w milisekundach,
	currentGame->t1 = currentGame->t2;

	currentGame->worldTime += currentGame->delta;

	currentGame->fpsTimer += currentGame->delta;
	if (currentGame->fpsTimer > 0.5) {
		currentGame->fps = currentGame->frames * 2;
		currentGame->frames = 0;
		currentGame->fpsTimer -= 0.5;
	};

}

void initCurrentGame(struct Game* currentGame) {
	currentGame->t1 = SDL_GetTicks();
	currentGame->score = 0;
	currentGame->frames = 0;
	currentGame->fpsTimer = 0;
	currentGame->fps = 0;
	currentGame->worldTime = 0;
	currentGame->hearts = 4;
	currentGame->currentMap = 1;
	currentGame->death = false;
	currentGame->continueGame = 1;
	currentGame->currentTime = 0;
	currentGame->win = 0;
}

void initMario(struct Sprite* mario, SDL_Rect* rcSrc) {
	mario->x = 50; // poczπtkowa pozycja x
	mario->y = SCREEN_HEIGHT - 2 * SPRITE_SIZE; // poczπtkowa pozycja y
	mario->xSpeed = 0;
	mario->ySpeed = 0;
	mario->isJumping = false;

	rcSrc->x = SPRITE_SIZE;
	rcSrc->y = 0;
	rcSrc->w = SPRITE_SIZE;
	rcSrc->h = SPRITE_SIZE;
}

void initNewGame(struct Sprite* mario, SDL_Rect* rcSrc, struct Game* currentGame, struct Coin* coin, struct Barrel* barrel) {
	initMario(mario, rcSrc);
	initCurrentGame(currentGame);
	initCoins(coin);
	initBarrels(barrel);
}

int setMap(int map[ROWS][COLUMNS], int newMap[ROWS][COLUMNS]) {
	for (int i = 0; i < ROWS; i++) {
		for (int j = 0; j < COLUMNS; j++) {
			map[i][j] = newMap[i][j];
		}
	}
	return map[ROWS][COLUMNS];
}

void CheckEdges(struct Sprite* mario, struct Game* currentGame, struct Barrel* barrel, struct Coin* coin, int map[ROWS][COLUMNS], SDL_Rect* rcSrc) {
	if (mario->x < 0) {
		mario->x = 0;
	}
	else if (mario->x > SCREEN_WIDTH - SPRITE_SIZE) {
		mario->x = SCREEN_WIDTH - SPRITE_SIZE;
	}
	if (mario->y < 0) {
		mario->y = 0;
	}
	else if (mario->y > SCREEN_HEIGHT - SPRITE_SIZE) {
		mario->y = SCREEN_HEIGHT - SPRITE_SIZE;
	}

	if (mario->y == 128 && currentGame->currentMap != 3) {
		currentGame->currentMap += 1;
		currentGame->score += 800;
		initMario(mario, rcSrc);
		initBarrels(barrel);
		initCoins(coin);

	}
	else if (mario->y == 128 && currentGame->currentMap == 3) {
		currentGame->score += 800;
		currentGame->currentTime = currentGame->worldTime;
		currentGame->continueGame = 0;
		currentGame->win = 1;

	}
};

void drawDeath1(SDL_Surface* screen, SDL_Surface* charset, struct Game* currentGame, SDL_Renderer* renderer) {
	char text[128];
	int czarny = SDL_MapRGB(screen->format, 0x00, 0x00, 0x00);
	int zielony = SDL_MapRGB(screen->format, 0x00, 0xFF, 0x00);
	int czerwony = SDL_MapRGB(screen->format, 0xFF, 0x00, 0x00);
	int niebieski = SDL_MapRGB(screen->format, 0x11, 0x11, 0xCC);
	SDL_FillRect(screen, NULL, czarny);

	DrawRectangle(screen, SCREEN_WIDTH / 4, SCREEN_HEIGHT / 4, SCREEN_WIDTH / 2, 50, czerwony, niebieski);

	sprintf(text, "Score= %.0f  time = %.1lf s  ", currentGame->score, currentGame->currentTime);
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, SCREEN_HEIGHT / 4 + 5, text, charset);

	sprintf(text, "Remaining hearts= %d", currentGame->hearts);
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, SCREEN_HEIGHT / 4 + 20, text, charset);

	sprintf(text, "Press enter to continue, n to start new game");
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, SCREEN_HEIGHT / 4 + 35, text, charset);
}

void drawDeath2(SDL_Surface* screen, SDL_Surface* charset, struct Game* currentGame, SDL_Renderer* renderer) {
	char text[128];
	int czarny = SDL_MapRGB(screen->format, 0x00, 0x00, 0x00);
	int zielony = SDL_MapRGB(screen->format, 0x00, 0xFF, 0x00);
	int czerwony = SDL_MapRGB(screen->format, 0xFF, 0x00, 0x00);
	int niebieski = SDL_MapRGB(screen->format, 0x11, 0x11, 0xCC);
	SDL_FillRect(screen, NULL, czarny);

	DrawRectangle(screen, SCREEN_WIDTH / 4, SCREEN_HEIGHT / 4, SCREEN_WIDTH / 2, 50, czerwony, niebieski);

	sprintf(text, "Score= %.0f  time = %.1lf s  ", currentGame->score, currentGame->currentTime);
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, SCREEN_HEIGHT / 4 + 5, text, charset);

	sprintf(text, "Remaining hearts= %d", currentGame->hearts);
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, SCREEN_HEIGHT / 4 + 20, text, charset);

	sprintf(text, "Press n to start new game");
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, SCREEN_HEIGHT / 4 + 35, text, charset);
}

void deathInfo(SDL_Surface* charset, SDL_Surface* screen, struct Game* currentGame, SDL_Renderer* renderer, SDL_Texture* scrtex) {
	SDL_RenderClear(renderer);

	if (currentGame->hearts > 0) {
		drawDeath1(screen, charset, currentGame, renderer);
	}
	else if (currentGame->hearts == 0) {
		drawDeath2(screen, charset, currentGame, renderer);
	}

	SDL_UpdateTexture(scrtex, NULL, screen->pixels, screen->pitch);
	SDL_RenderCopy(renderer, scrtex, NULL, NULL);
	SDL_RenderPresent(renderer);
}

void drawWin(SDL_Surface* charset, SDL_Surface* screen, struct Game* currentGame, SDL_Renderer* renderer, SDL_Texture* scrtex) {
	SDL_RenderClear(renderer);

	char text[128];
	int czarny = SDL_MapRGB(screen->format, 0x00, 0x00, 0x00);
	int zielony = SDL_MapRGB(screen->format, 0x00, 0xFF, 0x00);
	int czerwony = SDL_MapRGB(screen->format, 0xFF, 0x00, 0x00);
	int niebieski = SDL_MapRGB(screen->format, 0x11, 0x11, 0xCC);
	SDL_FillRect(screen, NULL, czarny);

	DrawRectangle(screen, SCREEN_WIDTH / 4, SCREEN_HEIGHT / 4, SCREEN_WIDTH / 2, 50, czerwony, niebieski);

	sprintf(text, "Congratulations, you've won!", currentGame->hearts);
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, SCREEN_HEIGHT / 4 + 5, text, charset);

	sprintf(text, "Score= %.0f  time = %.1lf s  ", currentGame->score, currentGame->currentTime);
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, SCREEN_HEIGHT / 4 + 20, text, charset);

	sprintf(text, "Press n to start new game");
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, SCREEN_HEIGHT / 4 + 35, text, charset);

	SDL_UpdateTexture(scrtex, NULL, screen->pixels, screen->pitch);
	SDL_RenderCopy(renderer, scrtex, NULL, NULL);
	SDL_RenderPresent(renderer);
}

void updateGame(SDL_Surface* charset, SDL_Surface* screen, struct Sprite* mario, struct Barrel* barrel, struct Game* currentGame, struct Coin* coin, SDL_Rect* rcSrc, int map[ROWS][COLUMNS], SDL_Renderer* renderer, SDL_Texture* scrtex, SDL_Texture* spriteTexture, SDL_Texture* texture, SDL_Texture* barrelTexture, SDL_Texture* monkeTexture, SDL_Texture* additionalsTexture, SDL_Rect* bSrc, SDL_Rect* mSrc) {
	if (currentGame->continueGame) {
		updateTime(currentGame);
		moveBarrels(barrel, currentGame, map);
		CheckEdges(mario, currentGame, barrel, coin, map, rcSrc);
		CheckCollision(mario, barrel, currentGame, renderer, additionalsTexture);
		int row = mario->y / TILE_SIZE;
		int col = (mario->x + SPRITE_SIZE / 2) / TILE_SIZE;

		static bool isJumping = false;
		float gravity = 8;
		float maxFallSpeed = 4;
		float myJumpForce = 32;
		float currentJumpSpeed = 0.0;
		static float startpos = 0;

		double time = currentGame->worldTime;

		// Sprawdzenie, czy mario jest w trakcie skoku
		if (mario->ySpeed == 0 && !isJumping && map[row + 1][col] == 1 && mario->isJumping) {
			isJumping = true;
			currentJumpSpeed = 0.6;
			startpos = mario->y;
		}

		// Aktualizowanie pozycji mario w trakcie skoku
		if (isJumping && mario->y > 0) {
			mario->ySpeed += currentJumpSpeed;
			mario->y -= mario->ySpeed;

			if (startpos - mario->y > 35) {
				// Zmiana kierunku skoku na opadanie
				currentJumpSpeed = -1.2;
				mario->ySpeed += currentJumpSpeed * gravity * currentGame->delta;
				mario->y -= mario->ySpeed;
			}

			// Ustawienie maksymalnej prÍdkoúci opadania
			if (mario->ySpeed > maxFallSpeed) {
				mario->ySpeed = maxFallSpeed;
			}

			row = mario->y / TILE_SIZE;
			col = (mario->x + SPRITE_SIZE / 2) / TILE_SIZE;

			// Sprawdenie kolizji z pod≥oøem podczas skoku
			if (map[row + 1][col] == 1) {
				mario->ySpeed = 0;
				mario->y = row * TILE_SIZE;
				startpos = 0;
				isJumping = false;
				mario->isJumping = false;
				if (rcSrc->x == 128) {
					rcSrc->x = 0;
				}
				else if (rcSrc->x == 160) {
					rcSrc->x = 32;
				}
			}
		}

		SDL_RenderClear(renderer);
		drawGame(screen, charset, mario, barrel, currentGame, coin, renderer, scrtex, spriteTexture, texture, barrelTexture, monkeTexture, additionalsTexture, rcSrc, map, bSrc, mSrc);
	}
	else if (currentGame->continueGame == 0 && currentGame->win == 1) {
		drawWin(charset, screen, currentGame, renderer, scrtex);
	}
	else {
		deathInfo(charset, screen, currentGame, renderer, scrtex);
	}
}


void handle_event(SDL_Event event, struct Sprite* mario, struct Barrel* barrel, struct Game* currentGame, struct Coin* coin, SDL_Rect* rcSrc, int* quit, int map[ROWS][COLUMNS], SDL_Renderer* renderer, SDL_Texture* spriteTexture, SDL_Texture* texture, SDL_Texture* barrelTexture) {
	static Uint32 lastFrameTime = 0;  // czas ostatniej zmiany klatki
	Uint32 currentTime = SDL_GetTicks();  // aktualny czas

	switch (event.type) {
	case SDL_KEYDOWN:
		switch (event.key.keysym.sym) {
		case SDLK_ESCAPE:
			printf("Escape key pressed\n");
			*quit = 1;
			break;
		case SDLK_RIGHT:
			if (CheckPlatform(mario, map)) {
				if (currentTime - lastFrameTime > ANIMATION_DELAY) {
					if (rcSrc->x == 96) {
						rcSrc->x = 32;
					}
					else
						rcSrc->x = 96;

					if (mario->xSpeed == 0) {
						mario->xSpeed = 2;
					}
					else if (mario->xSpeed < MARIO_X_SPEED) {
						mario->xSpeed += ACCELERATION;
					}
					else if (mario->xSpeed > MARIO_X_SPEED) {
						mario->xSpeed = MARIO_X_SPEED;
					}

					mario->x += mario->xSpeed;
					lastFrameTime = currentTime;
				}
			}
			break;
		case SDLK_LEFT:
			if (CheckPlatform(mario, map)) {
				if (currentTime - lastFrameTime > ANIMATION_DELAY) {
					if (rcSrc->x == 64) {
						rcSrc->x = 0;
					}
					else
						rcSrc->x = 64;

					if (mario->xSpeed == 0) {
						mario->xSpeed = 2;
					}
					else if (mario->xSpeed < MARIO_X_SPEED) {
						mario->xSpeed += ACCELERATION;
					}
					else if (mario->xSpeed > MARIO_X_SPEED) {
						mario->xSpeed = MARIO_X_SPEED;
					}

					mario->x -= mario->xSpeed;
					lastFrameTime = currentTime;
				}
			}
			break;
		case SDLK_UP:
			if (CheckLadderUp(mario, map)) {
				if (currentTime - lastFrameTime > ANIMATION_DELAY) {
					if (rcSrc->x == 192) {
						rcSrc->x = 224;
					}
					else
						rcSrc->x = 192;
					mario->y -= MARIO_Y_SPEED;
					lastFrameTime = currentTime;
				}
			}
			else if (!CheckLadderDown(mario, map)) {
				if (CheckJump(mario, map)) {
					if (rcSrc->x == 0) {
						rcSrc->x = 128;
					}
					else
						rcSrc->x = 160;
					mario->isJumping = true;
				}
			}
			break;
		case SDLK_DOWN:
			if (CheckLadderDown(mario, map)) {
				if (currentTime - lastFrameTime > ANIMATION_DELAY) {
					if (rcSrc->x == 192) {
						rcSrc->x = 224;
					}
					else
						rcSrc->x = 192;
					mario->y += MARIO_Y_SPEED;
					lastFrameTime = currentTime;
				}
			}
			break;
		case SDLK_1:
			currentGame->currentMap = 1;
			initMario(mario, rcSrc);
			initBarrels(barrel);
			initCoins(coin);
			break;
		case SDLK_2:
			currentGame->currentMap = 2;
			initMario(mario, rcSrc);
			initBarrels(barrel);
			initCoins(coin);
			break;
		case SDLK_3:
			currentGame->currentMap = 3;
			initMario(mario, rcSrc);
			initBarrels(barrel);
			initCoins(coin);
			break;
		case SDLK_n:
			initNewGame(mario, rcSrc, currentGame, coin, barrel);
			mario->isJumping = true;
			break;
		case SDLK_5:
			mario->y = 192;
			mario->x = 500;
			break;
		case SDLK_RETURN:
			if (currentGame->continueGame == 0 && currentGame->hearts != 0 && currentGame->win != 1) {
				currentGame->continueGame = 1;
				currentGame->worldTime = currentGame->currentTime;
				initBarrels(barrel);
				initMario(mario, rcSrc);
			}
			break;
		}
		break;
	case SDL_KEYUP:
		switch (event.key.keysym.sym) {
		case SDLK_RIGHT:
			mario->xSpeed = 0.0;
			rcSrc->x = 32;
			break;
		case SDLK_LEFT:
			mario->xSpeed = 0.0;
			rcSrc->x = 0;
			break;
		}
		break;

	case SDL_QUIT:
		*quit = 1;
		break;


	}
};

void destroyAll(SDL_Surface* charset, SDL_Surface* screen, SDL_Texture* spriteTexture,
	SDL_Texture* scrtex, SDL_Texture* texture, SDL_Texture* barrelTexture,
	SDL_Texture* monkeTexture, SDL_Texture* additionalsTexture,
	SDL_Renderer* renderer, SDL_Window* window) {
	SDL_FreeSurface(charset);
	SDL_FreeSurface(screen);
	SDL_DestroyTexture(spriteTexture);
	SDL_DestroyTexture(scrtex);
	SDL_DestroyTexture(texture);
	SDL_DestroyTexture(barrelTexture);
	SDL_DestroyTexture(monkeTexture);
	SDL_DestroyTexture(additionalsTexture);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
}


// main
#ifdef __cplusplus
extern "C"
#endif
int main(int argc, char** argv) {
	int quit = 0;
	SDL_Event event;
	SDL_Surface* screen, * charset;
	SDL_Rect rcSprite, rcSrc, bSrc, mSrc;
	SDL_Texture* scrtex, * texture, * spriteTexture, * barrelTexture, * monkeTexture, * additionalsTexture;
	SDL_Window* window;
	SDL_Renderer* renderer;

	int map[ROWS][COLUMNS];
	int map1[ROWS][COLUMNS];
	int map2[ROWS][COLUMNS];
	int map3[ROWS][COLUMNS];

	if (SDL_Init(SDL_INIT_EVERYTHING) != 0) {
		printf("SDL_Init error: %s\n", SDL_GetError());
		return 1;
	}

	if (SDL_CreateWindowAndRenderer(SCREEN_WIDTH, SCREEN_HEIGHT, SDL_RENDERER_PRESENTVSYNC,
		&window, &renderer) != 0) {
		SDL_Quit();
		printf("SDL_CreateWindowAndRenderer error: %s\n", SDL_GetError());
		return 1;
	};

	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
	SDL_RenderSetLogicalSize(renderer, SCREEN_WIDTH, SCREEN_HEIGHT);
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);

	SDL_SetWindowTitle(window, "DONKEY KONG");

	screen = SDL_CreateRGBSurface(0, SCREEN_WIDTH, SCREEN_HEIGHT, 32,
		0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);

	scrtex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
		SDL_TEXTUREACCESS_STREAMING,
		SCREEN_WIDTH, SCREEN_HEIGHT);

	SDL_ShowCursor(SDL_DISABLE);

	charset = SDL_LoadBMP("./cs8x8.bmp");
	if (charset == NULL) {
		printf("SDL_LoadBMP(cs8x8.bmp) error: %s\n", SDL_GetError());
		quit = 1;
		SDL_Quit();
		return 1;
	};
	SDL_SetColorKey(charset, true, 0x000000);

	texture = loadTexture(renderer, "./map.bmp");
	spriteTexture = loadTexture(renderer, "./mario.bmp");
	barrelTexture = loadTexture(renderer, "./barrels.bmp");
	monkeTexture = loadTexture(renderer, "./monke.bmp");
	additionalsTexture = loadTexture(renderer, "./additionals.bmp");

	Sprite mario;
	Game currentGame;
	Coin coin[COIN_AMOUNT];
	Barrel barrel[BARRELS_AMOUNT];

	LoadMap("lvl1.txt", map1);
	LoadMap("lvl2.txt", map2);
	LoadMap("lvl3.txt", map3);

	bSrc.x = 0;
	mSrc.x = 0;

	initNewGame(&mario, &rcSrc, &currentGame, &coin[COIN_AMOUNT], &barrel[BARRELS_AMOUNT]);

	while (!quit) {
		if (currentGame.currentMap == 1) {
			setMap(map, map1);
		}
		else if (currentGame.currentMap == 2) {
			setMap(map, map2);
		}
		else if (currentGame.currentMap == 3) {
			setMap(map, map3);
		}

		if (SDL_PollEvent(&event)) {
			handle_event(event, &mario, &barrel[BARRELS_AMOUNT], &currentGame, &coin[COIN_AMOUNT], &rcSrc, &quit, map, renderer, spriteTexture, texture, barrelTexture);
		}

		updateGame(charset, screen, &mario, &barrel[BARRELS_AMOUNT], &currentGame, &coin[COIN_AMOUNT], &rcSrc, map, renderer, scrtex, spriteTexture, texture, barrelTexture, monkeTexture, additionalsTexture, &bSrc, &mSrc);
		currentGame.frames++;
	};

	destroyAll(charset, screen, spriteTexture, scrtex, texture,
		barrelTexture, monkeTexture, additionalsTexture, renderer, window);
	SDL_Quit();
	return 0;
};
