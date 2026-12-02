#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <memory>
#include <time.h>
#include <cstdlib>
#include <fstream>
#include <optional>
#include <iostream>
#include <cmath>
#include <cstdint>
#include <vector>
#include <deque>
#include <string>
using namespace std;
using namespace sf;
Font font;
Text titleText(font);
Text menuOptions[3] = { Text(font), Text(font), Text(font) };
int selectedOption = 0;
Text scoreText(font);
Text livesText(font);
char powerup = '\0';
const int WIDTH = 600, HEIGHT = 700;
const int MENU = 0, PLAYING = 1, GAMEOVER = 2;
const float PADDLE_WIDTH = 100.f;
const float PADDLE_HEIGHT = 14.f;
const float WIDE_PADDLE_WIDTH = 150.f;
const float BALL_RADIUS = 6.f;
const float BALL_SIZE = 12.f;
const float PADDLE_Y = 650.f;
int gamestate = MENU;
int lives = 3;
int dx = 0, dy = 0;
int bricks[8][10];
int score = 0;
int rows, cols;
int widetimer = 0;
float powerx, powery;
float initial_paddleX = 250.f;
float paddleX = initial_paddleX;
float initial_ballX = 294.f;
float initial_ballY = 638.f;
float ballX = initial_ballX;
float ballY = initial_ballY;
bool gamestart = false, gamestarted = true, showNosave = false, power = false, wideactive = false;
bool won = false;
RectangleShape paddle({ 100.f, 14.f });
RectangleShape powerShape({ 25.f, 20.f });
CircleShape ball(6.f);
void starter() //generates a random level and saves it to another file i.e. level.txt
{
	ofstream out("level.txt");
	int rows = 8, cols = 10;
	int temp;
	if (out.is_open()) {
		out << rows << " " << cols << endl;

		for (int i = 0; i < rows; i++) {
			for (int j = 0; j < cols; j++) {
				temp = (rand() % 4);
				out << temp << " ";
			}
			out << endl;
		}


		out.close();
	}
	else {
		cout << "Error opening file.\n";
	}
}
void loadlevel() //Loads the level from the file level.txt or makes a new one if the file is not present
{
	ifstream fin("level.txt");
	if (!fin.is_open()) {
		cout << "Error opening file";
		return;
	}

	fin >> rows >> cols;

	for (int i = 0; i < rows; i++) {
		for (int j = 0; j < cols; j++) {
			fin >> bricks[i][j];
		}
	}
}

/* =====================================================================
   VISUAL EFFECTS LAYER  (front-end only - reads game state, never writes it,
   never touches rand() so the game's random sequence is unaffected)
   ===================================================================== */
static const float FX_PI = 3.14159265f;
Clock fxClock;
float fxLastT = 0.f;
float fxDt = 0.016f;
float fxNow = 0.f;

void fxTick() {
	fxNow = fxClock.getElapsedTime().asSeconds();
	fxDt = fxNow - fxLastT;
	if (fxDt > 0.05f) fxDt = 0.05f;
	if (fxDt < 0.f) fxDt = 0.f;
	fxLastT = fxNow;
}

Color mk(int r, int g, int b, int a = 255) {
	if (r < 0) r = 0; if (r > 255) r = 255;
	if (g < 0) g = 0; if (g > 255) g = 255;
	if (b < 0) b = 0; if (b > 255) b = 255;
	if (a < 0) a = 0; if (a > 255) a = 255;
	return Color((uint8_t)r, (uint8_t)g, (uint8_t)b, (uint8_t)a);
}
Color fxLerp(Color a, Color b, float t) {
	return mk((int)(a.r + (b.r - a.r) * t), (int)(a.g + (b.g - a.g) * t),
		(int)(a.b + (b.b - a.b) * t), (int)(a.a + (b.a - a.a) * t));
}

// private visual-only random generator (does NOT use rand())
unsigned fxSeed = 2463534242u;
float fxRnd() {
	fxSeed ^= fxSeed << 13;
	fxSeed ^= fxSeed >> 17;
	fxSeed ^= fxSeed << 5;
	return (fxSeed & 0xFFFFFF) / 16777215.f;
}

void fxGradRect(RenderWindow& w, float x, float y, float wd, float ht, Color top, Color bot) {
	VertexArray va(PrimitiveType::TriangleStrip, 4);
	va[0].position = { x, y };           va[0].color = top;
	va[1].position = { x + wd, y };      va[1].color = top;
	va[2].position = { x, y + ht };      va[2].color = bot;
	va[3].position = { x + wd, y + ht }; va[3].color = bot;
	w.draw(va);
}

void fxRoundRect(RenderWindow& w, float x, float y, float wd, float ht, float r,
	Color fill, Color outline = Color(0, 0, 0, 0), float th = 0.f) {
	if (r > wd / 2) r = wd / 2;
	if (r > ht / 2) r = ht / 2;
	ConvexShape s;
	const int N = 6;
	s.setPointCount(4 * (N + 1));
	float cx[4] = { x + wd - r, x + wd - r, x + r, x + r };
	float cy[4] = { y + r, y + ht - r, y + ht - r, y + r };
	float a0[4] = { -90.f, 0.f, 90.f, 180.f };
	int idx = 0;
	for (int k = 0; k < 4; k++) {
		for (int i = 0; i <= N; i++) {
			float ang = (a0[k] + 90.f * i / N) * FX_PI / 180.f;
			s.setPoint(idx++, { cx[k] + r * cos(ang), cy[k] + r * sin(ang) });
		}
	}
	s.setFillColor(fill);
	if (th > 0.f) { s.setOutlineColor(outline); s.setOutlineThickness(th); }
	w.draw(s);
}

CircleShape fxCircle(32.f);
void fxGlow(RenderWindow& w, float cx, float cy, float radius, Color c, int layers = 8) {
	fxCircle.setPointCount(36);
	for (int i = layers; i >= 1; i--) {
		float rr = radius * i / layers;
		fxCircle.setRadius(rr);
		fxCircle.setOrigin({ rr, rr });
		fxCircle.setPosition({ cx, cy });
		float k = (float)(layers - i + 1) / layers;
		fxCircle.setFillColor(mk(c.r, c.g, c.b, (int)(c.a * k * k * 0.9f / (layers * 0.35f))));
		w.draw(fxCircle, RenderStates(BlendAdd));
	}
}

void fxText(RenderWindow& w, const string& s, unsigned size, float x, float y, Color fill,
	Color outline, float th, bool center, bool bold = true) {
	Text t(font);
	t.setString(s);
	t.setCharacterSize(size);
	if (bold) t.setStyle(Text::Bold);
	t.setFillColor(fill);
	t.setOutlineColor(outline);
	t.setOutlineThickness(th);
	FloatRect b = t.getLocalBounds();
	if (center) x = 300.f - b.size.x / 2.f - b.position.x;
	t.setPosition({ x, y });
	w.draw(t);
}

void fxGlowText(RenderWindow& w, const string& s, unsigned size, float y, Color fill, Color glow) {
	Text t(font);
	t.setString(s);
	t.setCharacterSize(size);
	t.setStyle(Text::Bold);
	FloatRect b = t.getLocalBounds();
	float x = 300.f - b.size.x / 2.f - b.position.x;
	for (int ring = 3; ring >= 1; ring--) {
		for (int k = 0; k < 8; k++) {
			float a = k * FX_PI / 4.f;
			t.setFillColor(mk(glow.r, glow.g, glow.b, 28));
			t.setPosition({ x + cos(a) * ring * 2.5f, y + sin(a) * ring * 2.5f });
			w.draw(t, RenderStates(BlendAdd));
		}
	}
	t.setFillColor(mk(0, 0, 0, 160));
	t.setPosition({ x + 3.f, y + 4.f });
	w.draw(t);
	t.setFillColor(fill);
	t.setOutlineColor(mk(255, 255, 255, 90));
	t.setOutlineThickness(1.f);
	t.setPosition({ x, y });
	w.draw(t);
}

void fxHeart(RenderWindow& w, float cx, float cy, float s, Color c) {
	float r = s * 0.27f;
	CircleShape a(r);
	a.setOrigin({ r, r });
	a.setFillColor(c);
	a.setPosition({ cx - r, cy - r * 0.4f });
	w.draw(a);
	a.setPosition({ cx + r, cy - r * 0.4f });
	w.draw(a);
	ConvexShape t(3);
	t.setPoint(0, { cx - 2 * r + 0.6f, cy - 0.05f * r });
	t.setPoint(1, { cx + 2 * r - 0.6f, cy - 0.05f * r });
	t.setPoint(2, { cx, cy + 2.0f * r });
	t.setFillColor(c);
	w.draw(t);
}

Color fxBrickColor(int level) {
	if (level == 1) return mk(70, 230, 130);
	if (level == 2) return mk(255, 205, 60);
	return mk(255, 70, 100);
}

void fxBackground(RenderWindow& w) {
	fxGradRect(w, 0, 0, 600, 700, mk(8, 8, 28), mk(38, 14, 62));
	// breathing nebula glows
	fxGlow(w, 120, 260, 260, mk(70, 40, 190, (int)(70 + 25 * sin(fxNow * 0.6f))), 10);
	fxGlow(w, 500, 520, 280, mk(190, 40, 140, (int)(60 + 25 * sin(fxNow * 0.5f + 2))), 10);
	fxGlow(w, 300, 680, 220, mk(30, 120, 200, 60), 8);
	// twinkling, drifting stars
	RectangleShape st;
	for (int i = 0; i < 110; i++) {
		float x = fmodf(i * 97.31f, 600.f);
		float sp = 4.f + (i % 5) * 5.f;
		float y = fmodf(i * 53.77f + fxNow * sp, 700.f);
		int a = (int)(110 + 110 * sin(fxNow * 2.f + i));
		float sz = 1.f + (i % 3) * 0.8f;
		st.setSize({ sz, sz });
		st.setPosition({ x, y });
		st.setFillColor(mk(200 + (i % 3) * 20, 210, 255, a));
		w.draw(st);
	}
}

/* =====================================================================
   AUDIO LAYER  (front-end only). All sounds are synthesised in code, so no
   audio files are needed. It only OBSERVES game variables (never writes
   them) and reacts when they change.
   ===================================================================== */
const unsigned SFX_RATE = 44100;
enum {
	SFX_HIT, SFX_BREAK, SFX_PADDLE, SFX_WALL, SFX_LAUNCH, SFX_LOSELIFE, SFX_SPAWN,
	SFX_POWERUP, SFX_ONEUP, SFX_EXPIRE, SFX_MOVE, SFX_SELECT, SFX_WIN, SFX_LOSE,
	SFX_NOSAVE, SFX_COUNT
};
SoundBuffer sfxBuffers[SFX_COUNT];
SoundBuffer sfxMusicBuffer;
vector<unique_ptr<Sound>> sfxSounds;
unique_ptr<Sound> sfxMusic;
bool sfxReady = false, sfxTried = false, sfxMuted = false;

float synMidi(int m) { return 440.f * pow(2.f, (m - 69) / 12.f); }

// wave: 0 sine, 1 square, 2 triangle, 3 saw, 4 noise
void synNote(vector<float>& m, float t0, float f0, float f1, float dur, int wave, float vol, float decay = 2.f) {
	size_t s0 = (size_t)(t0 * SFX_RATE), n = (size_t)(dur * SFX_RATE);
	if (m.size() < s0 + n) m.resize(s0 + n, 0.f);
	float phase = 0.f;
	unsigned nz = 2463534242u + (unsigned)s0;
	for (size_t i = 0; i < n; i++) {
		float t = (float)i / (float)n;
		float f = f0 + (f1 - f0) * t;
		phase += f / SFX_RATE;
		phase -= floor(phase);
		float v;
		if (wave == 0) v = sin(2.f * FX_PI * phase);
		else if (wave == 1) v = phase < 0.5f ? 1.f : -1.f;
		else if (wave == 2) v = 4.f * fabsf(phase - 0.5f) - 1.f;
		else if (wave == 3) v = 2.f * phase - 1.f;
		else { nz ^= nz << 13; nz ^= nz >> 17; nz ^= nz << 5; v = (nz & 0xFFFF) / 32767.5f - 1.f; }
		float att = (float)i / (0.004f * SFX_RATE);
		if (att > 1.f) att = 1.f;
		m[s0 + i] += v * vol * att * pow(1.f - t, decay);
	}
}

bool synToBuffer(SoundBuffer& b, vector<float>& m) {
	if (m.empty()) return false;
	vector<int16_t> s(m.size());
	for (size_t i = 0; i < m.size(); i++) {
		float x = m[i];
		if (x > 1.f) x = 1.f;
		if (x < -1.f) x = -1.f;
		s[i] = (int16_t)(x * 30000.f);
	}
	return b.loadFromSamples(s.data(), s.size(), 1, SFX_RATE, { SoundChannel::Mono });
}

void sfxInit() {
	sfxTried = true;
	vector<float> m;
	bool ok = true;

	m.clear(); synNote(m, 0, 700, 900, 0.08f, 2, 0.5f, 1.5f); synNote(m, 0, 1400, 1400, 0.025f, 1, 0.12f, 1.f);
	ok &= synToBuffer(sfxBuffers[SFX_HIT], m);
	m.clear(); synNote(m, 0, 0, 0, 0.18f, 4, 0.35f, 2.f); synNote(m, 0, 520, 140, 0.2f, 0, 0.45f, 2.f);
	ok &= synToBuffer(sfxBuffers[SFX_BREAK], m);
	m.clear(); synNote(m, 0, 220, 340, 0.09f, 1, 0.28f, 1.5f);
	ok &= synToBuffer(sfxBuffers[SFX_PADDLE], m);
	m.clear(); synNote(m, 0, 190, 140, 0.06f, 0, 0.5f, 1.5f);
	ok &= synToBuffer(sfxBuffers[SFX_WALL], m);
	m.clear(); synNote(m, 0, 300, 900, 0.25f, 0, 0.4f, 0.8f); synNote(m, 0, 150, 450, 0.25f, 2, 0.25f, 0.8f);
	ok &= synToBuffer(sfxBuffers[SFX_LAUNCH], m);
	m.clear(); synNote(m, 0, 420, 70, 0.55f, 3, 0.3f, 1.2f); synNote(m, 0, 210, 35, 0.55f, 0, 0.3f, 1.2f);
	ok &= synToBuffer(sfxBuffers[SFX_LOSELIFE], m);
	m.clear(); synNote(m, 0, 880, 880, 0.06f, 1, 0.15f, 1.f); synNote(m, 0.07f, 1175, 1175, 0.08f, 1, 0.15f, 1.f);
	ok &= synToBuffer(sfxBuffers[SFX_SPAWN], m);
	{
		int n[4] = { 72, 76, 79, 84 };
		m.clear();
		for (int i = 0; i < 4; i++) {
			synNote(m, i * 0.07f, synMidi(n[i]), synMidi(n[i]), 0.14f, 2, 0.4f, 1.2f);
			synNote(m, i * 0.07f, synMidi(n[i]), synMidi(n[i]), 0.14f, 1, 0.1f, 1.2f);
		}
		ok &= synToBuffer(sfxBuffers[SFX_POWERUP], m);
	}
	{
		int n[6] = { 76, 79, 88, 84, 88, 91 };
		m.clear();
		for (int i = 0; i < 6; i++)
			synNote(m, i * 0.07f, synMidi(n[i]), synMidi(n[i]), 0.12f, 1, 0.2f, 1.2f);
		ok &= synToBuffer(sfxBuffers[SFX_ONEUP], m);
	}
	m.clear(); synNote(m, 0, 400, 200, 0.25f, 2, 0.4f, 1.f);
	ok &= synToBuffer(sfxBuffers[SFX_EXPIRE], m);
	m.clear(); synNote(m, 0, 800, 800, 0.04f, 0, 0.35f, 1.f);
	ok &= synToBuffer(sfxBuffers[SFX_MOVE], m);
	m.clear(); synNote(m, 0, 500, 1000, 0.14f, 1, 0.2f, 1.f); synNote(m, 0, 500, 1000, 0.14f, 2, 0.3f, 1.f);
	ok &= synToBuffer(sfxBuffers[SFX_SELECT], m);
	{
		int n[6] = { 72, 76, 79, 84, 79, 84 };
		float t[6] = { 0.f, 0.15f, 0.3f, 0.45f, 0.6f, 0.8f };
		float d[6] = { 0.14f, 0.14f, 0.14f, 0.14f, 0.14f, 0.6f };
		m.clear();
		for (int i = 0; i < 6; i++) {
			synNote(m, t[i], synMidi(n[i]), synMidi(n[i]), d[i], 1, 0.2f, 1.f);
			synNote(m, t[i], synMidi(n[i] - 12), synMidi(n[i] - 12), d[i], 2, 0.25f, 1.f);
		}
		ok &= synToBuffer(sfxBuffers[SFX_WIN], m);
	}
	{
		int n[4] = { 67, 64, 60, 55 };
		float t[4] = { 0.f, 0.25f, 0.5f, 0.75f };
		float d[4] = { 0.22f, 0.22f, 0.22f, 0.8f };
		m.clear();
		for (int i = 0; i < 4; i++) {
			synNote(m, t[i], synMidi(n[i]), synMidi(n[i]) * 0.97f, d[i], 3, 0.2f, 1.f);
			synNote(m, t[i], synMidi(n[i] - 12), synMidi(n[i] - 12), d[i], 2, 0.25f, 1.f);
		}
		ok &= synToBuffer(sfxBuffers[SFX_LOSE], m);
	}
	m.clear(); synNote(m, 0, 150, 150, 0.1f, 1, 0.25f, 0.5f); synNote(m, 0.14f, 150, 150, 0.12f, 1, 0.25f, 0.5f);
	ok &= synToBuffer(sfxBuffers[SFX_NOSAVE], m);

	// background music loop: Am - F - C - G chiptune
	{
		const float step = 0.2f;
		int chord[4][3] = { {57,60,64}, {53,57,60}, {60,64,67}, {55,59,62} };
		int root[4] = { 45, 41, 48, 43 };
		int arp[8] = { 0,1,2,1,0,1,2,1 };
		int lead[32] = { 81,-1,-1,79,-1,76,-1,-1,  77,-1,-1,76,-1,72,-1,-1,
						 79,-1,-1,76,-1,72,-1,76,  74,-1,-1,79,-1,71,-1,-1 };
		m.clear();
		for (int s = 0; s < 32; s++) {
			int c = s / 8, k = s % 8;
			float t = s * step;
			synNote(m, t, synMidi(chord[c][arp[k]] + 12), synMidi(chord[c][arp[k]] + 12), 0.22f, 2, 0.10f, 1.5f);
			if (k == 0 || k == 4) synNote(m, t, synMidi(root[c]), synMidi(root[c]), 0.38f, 2, 0.22f, 1.2f);
			if (k % 2 == 1) synNote(m, t, 0, 0, 0.04f, 4, 0.04f, 3.f);
			if (lead[s] >= 0) synNote(m, t, synMidi(lead[s]), synMidi(lead[s]), 0.3f, 1, 0.045f, 1.f);
		}
		m.resize((size_t)(32 * step * SFX_RATE));
		ok &= synToBuffer(sfxMusicBuffer, m);
	}

	if (!ok) return;
	for (int i = 0; i < SFX_COUNT; i++)
		sfxSounds.push_back(make_unique<Sound>(sfxBuffers[i]));
	sfxMusic = make_unique<Sound>(sfxMusicBuffer);
	sfxMusic->setLooping(true);
	sfxMusic->setVolume(28.f);
	sfxReady = true;
}

void sfxPlay(int id, float pitch = 1.f) {
	if (!sfxReady || id < 0 || id >= SFX_COUNT) return;
	sfxSounds[id]->stop();
	sfxSounds[id]->setPitch(pitch);
	sfxSounds[id]->play();
}

// called once per frame from the three draw functions: reacts to state changes
void audioTick() {
	if (!sfxTried) sfxInit();
	if (!sfxReady) return;

	static bool pM = false;
	bool mNow = Keyboard::isKeyPressed(Keyboard::Key::M);
	if (mNow && !pM) {
		sfxMuted = !sfxMuted;
		Listener::setGlobalVolume(sfxMuted ? 0.f : 100.f);
	}
	pM = mNow;

	// music: plays on menu and in game, silent on the game-over screen
	if (gamestate == GAMEOVER) {
		if (sfxMusic->getStatus() == SoundSource::Status::Playing) sfxMusic->stop();
	}
	else {
		sfxMusic->setVolume(gamestate == MENU ? 20.f : 28.f);
		if (sfxMusic->getStatus() != SoundSource::Status::Playing) sfxMusic->play();
	}

	static bool init = false;
	static int pState = 0, pSel = 0, pLives = 0, pDx = 0, pDy = 0;
	static bool pStart = false, pWide = false, pPower = false, pNosave = false;

	if (init) {
		if (gamestate == MENU && pState == MENU) {
			if (selectedOption != pSel) sfxPlay(SFX_MOVE);
			if (showNosave && !pNosave) sfxPlay(SFX_NOSAVE);
		}
		if (pState == MENU && gamestate == PLAYING) sfxPlay(SFX_SELECT);
		if (pState == PLAYING && gamestate == PLAYING) {
			if (gamestart && !pStart) sfxPlay(SFX_LAUNCH);
			if (lives < pLives) sfxPlay(SFX_LOSELIFE);
			if (lives > pLives) sfxPlay(SFX_ONEUP);
			if (wideactive && !pWide) sfxPlay(SFX_POWERUP);
			if (!wideactive && pWide) sfxPlay(SFX_EXPIRE);
			if (power && !pPower) sfxPlay(SFX_SPAWN);
			if (pDy > 0 && dy < 0 && ballY > 600) sfxPlay(SFX_PADDLE);
			else if (pDy < 0 && dy > 0 && ballY <= 51) sfxPlay(SFX_WALL);
			else if (pDx * dx < 0 && (ballX <= 1 || ballX >= 587)) sfxPlay(SFX_WALL);
		}
		if (pState == PLAYING && gamestate == GAMEOVER) sfxPlay(won ? SFX_WIN : SFX_LOSE);
	}
	init = true;
	pState = gamestate; pSel = selectedOption; pLives = lives; pDx = dx; pDy = dy;
	pStart = gamestart; pWide = wideactive; pPower = power; pNosave = showNosave;
}

/* ---- particles ---- */
struct FxParticle { float x, y, vx, vy, life, maxlife, size; Color col; };
vector<FxParticle> fxParticles;
int fxPrevBricks[8][10];
bool fxPrevValid = false;

void fxBurst(float x, float y, Color c, int n, float speed) {
	for (int i = 0; i < n; i++) {
		float a = fxRnd() * 2.f * FX_PI;
		float sp = speed * (0.35f + fxRnd());
		FxParticle p;
		p.x = x; p.y = y;
		p.vx = cos(a) * sp; p.vy = sin(a) * sp - 30.f;
		p.maxlife = p.life = 0.45f + fxRnd() * 0.5f;
		p.size = 2.f + fxRnd() * 3.f;
		p.col = c;
		fxParticles.push_back(p);
	}
}

// watches the brick array (read-only) and spawns sparks when a brick is hit
void fxTrackBricks(bool spawn) {
	int changes = 0;
	if (fxPrevValid && spawn) {
		for (int r = 0; r < 8; r++)
			for (int c = 0; c < 10; c++)
				if (bricks[r][c] < fxPrevBricks[r][c]) changes++;
		if (changes > 0 && changes <= 4) {
			bool broke = false; int maxRemain = 0;
			for (int r = 0; r < 8; r++)
				for (int c = 0; c < 10; c++)
					if (bricks[r][c] < fxPrevBricks[r][c]) {
						if (bricks[r][c] == 0) broke = true;
						else maxRemain = max(maxRemain, bricks[r][c]);
					}
			if (broke) sfxPlay(SFX_BREAK);
			else sfxPlay(SFX_HIT, 0.85f + 0.15f * maxRemain);
			for (int r = 0; r < 8; r++)
				for (int c = 0; c < 10; c++)
					if (bricks[r][c] < fxPrevBricks[r][c]) {
						float bx = c * 60.f + 30.f, by = 100.f + r * 25.f + 12.f;
						Color col = fxBrickColor(fxPrevBricks[r][c]);
						if (bricks[r][c] == 0) fxBurst(bx, by, col, 22, 190.f);
						else fxBurst(bx, by, col, 7, 110.f);
					}
		}
	}
	for (int r = 0; r < 8; r++)
		for (int c = 0; c < 10; c++)
			fxPrevBricks[r][c] = bricks[r][c];
	fxPrevValid = true;
}

void fxUpdateDrawParticles(RenderWindow& w) {
	RectangleShape sq;
	for (size_t i = 0; i < fxParticles.size();) {
		FxParticle& p = fxParticles[i];
		p.life -= fxDt;
		if (p.life <= 0.f) { fxParticles.erase(fxParticles.begin() + i); continue; }
		p.vy += 420.f * fxDt;
		p.x += p.vx * fxDt;
		p.y += p.vy * fxDt;
		float k = p.life / p.maxlife;
		sq.setSize({ p.size * k + 1.f, p.size * k + 1.f });
		sq.setOrigin({ (p.size * k + 1.f) / 2.f, (p.size * k + 1.f) / 2.f });
		sq.setRotation(degrees(p.life * 600.f));
		sq.setPosition({ p.x, p.y });
		sq.setFillColor(mk(p.col.r, p.col.g, p.col.b, (int)(255 * k)));
		w.draw(sq, RenderStates(BlendAdd));
		i++;
	}
}

deque<Vector2f> fxTrail;

void drawbricks(RenderWindow& window) {

	const float BRICK_W = 60.f, BRICK_H = 25.f;   // one brick is 60 x 25 pixels 
	const float BRICKS_Y = 100.f;                 // the bricks start at y = 100 

	// faint backdrop grid behind the brick area
	RectangleShape line;
	for (int c = 0; c <= 10; c++) {
		line.setSize({ 1.f, rows * BRICK_H });
		line.setPosition({ c * BRICK_W, BRICKS_Y });
		line.setFillColor(mk(120, 140, 255, 14));
		window.draw(line);
	}
	for (int r = 0; r <= rows; r++) {
		line.setSize({ 10 * BRICK_W, 1.f });
		line.setPosition({ 0.f, BRICKS_Y + r * BRICK_H });
		line.setFillColor(mk(120, 140, 255, 14));
		window.draw(line);
	}

	for (int r = 0; r < rows; r++) {
		for (int c = 0; c < cols; c++) {
			if (bricks[r][c] != 0) {
				Color base = fxBrickColor(bricks[r][c]);
				float x = c * BRICK_W + 1, y = BRICKS_Y + r * BRICK_H + 1;
				float bw = BRICK_W - 2, bh = BRICK_H - 2;

				// soft neon underglow
				fxRoundRect(window, x - 2, y - 2, bw + 4, bh + 4, 6, mk(base.r, base.g, base.b, 38));
				// body (3D gradient)
				fxRoundRect(window, x, y, bw, bh, 4, fxLerp(base, mk(0, 0, 0), 0.45f));
				fxGradRect(window, x + 2, y + 2, bw - 4, bh - 4,
					fxLerp(base, mk(255, 255, 255), 0.35f), fxLerp(base, mk(0, 0, 0), 0.25f));
				// glossy top highlight
				RectangleShape hi({ bw - 8, 3.f });
				hi.setPosition({ x + 4, y + 3 });
				hi.setFillColor(mk(255, 255, 255, 110));
				window.draw(hi);
				// armour pips show how many hits remain
				for (int p = 0; p < bricks[r][c]; p++) {
					RectangleShape pip({ 4.f, 4.f });
					pip.setPosition({ x + bw / 2 - bricks[r][c] * 4.f + p * 8.f + 2.f, y + bh - 8.f });
					pip.setFillColor(mk(255, 255, 255, 170));
					window.draw(pip);
				}
				// travelling shimmer
				float sh = sin(fxNow * 2.2f - (c + r) * 0.55f);
				if (sh > 0.85f) {
					RectangleShape sw({ 8.f, bh - 4 });
					sw.setPosition({ x + 3 + (sh - 0.85f) / 0.15f * (bw - 14), y + 2 });
					sw.setFillColor(mk(255, 255, 255, 70));
					window.draw(sw, RenderStates(BlendAdd));
				}
			}
		}
	}


}
void initialiseObjects() {
	paddle.setPosition({ initial_paddleX, PADDLE_Y });
	ball.setPosition({ initial_ballX, initial_ballY });
}
void movePaddle() {
	if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) ||
		sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) {
		paddleX = paddleX - 8;          // true for every frame the key is held down 
		if (paddleX < 0)
			paddleX = 0;
	}

	if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) ||
		sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) {
		paddleX = paddleX + 8;          // true for every frame the key is held down 
		if (!wideactive) {
			if (paddleX > 500)
				paddleX = 500;
		}
		else {
			if (paddleX > 450)
				paddleX = 450;
		}

	}
}
void initialmoveball(int& dx, int& dy) //sets initial movement of ball from the paddel when the game is started
{

	dy = -5;
	if (rand() % 2)
		dx = 3;
	else
		dx = -3;

	gamestarted = false;

}
void spawnpowerup(float x, float y);


bool brickcollision() //checks if the ball hits a brick and updates the brick accordingly
{
	bool hit = false;
	int temp[4][2];
	int f = 0;


	for (int i = 0; i < 2; i++) {
		for (int j = 1; j >= 0; j--) {

			int x = ballX + (BALL_SIZE * j);
			int y = ballY + (BALL_SIZE * i);


			if (y >= 100 && y < 300 &&
				x >= 0 && x < 600) {

				int r = (y - 100) / 25;
				int c = x / 60;

				temp[f][0] = r;
				temp[f][1] = c;
			}
			else {
				temp[f][0] = -1;
				temp[f][1] = -1;
			}

			f++;
		}
	}


	for (int i = 0; i < f; i++) {

		if (temp[i][0] == -1)
			continue;

		for (int j = i + 1; j < f; j++) {

			if (temp[j][0] == temp[i][0] &&
				temp[j][1] == temp[i][1]) {

				temp[j][0] = -1;
				temp[j][1] = -1;
			}
		}
	}


	for (int i = 0; i < f; i++) {

		if (temp[i][0] >= 0 && temp[i][1] >= 0) {

			int r = temp[i][0];
			int c = temp[i][1];

			if (bricks[r][c] > 0) {
				bricks[r][c]--;
				hit = true;
				score += 10;
				if (bricks[r][c] == 0) {
					score += 40;
					spawnpowerup(c * 60, (r * 25) + 100);
				}
			}
		}
	}
	return hit;
}

void newgame() //it starts a new game as the name suggests it ;)
{
	score = 0;
	lives = 3;
	gamestart = false;
	gamestarted = true;
	won = false;
	dx = 0;
	dy = 0;
	paddleX = initial_paddleX;
	ballX = initial_ballX;
	ballY = initial_ballY;
	power = false;
	powerup = '\0';
	wideactive = false;
	widetimer = 0;
	paddle.setSize({ PADDLE_WIDTH, PADDLE_HEIGHT });

	starter();
	loadlevel();
	initialiseObjects();
	gamestate = PLAYING;

}

void savegame() //saves the game state to file savegame.txt. You're seriously reading this comment? (6_6)
{
	ofstream out("savegame.txt");
	if (!out.is_open()) {
		cout << "Error opening save file";
		return;
	}



	out << score << " " << lives << endl;

	for (int i = 0; i < rows; i++)
	{
		for (int j = 0; j < cols; j++) {
			out << bricks[i][j] << " ";
		}
		out << endl;
	}
	out.close();
}
bool loadgame() //loads game from savegame.txt. Seriously, you're still reading this comment? (6_6)  too much free time, huh? (6_6)
{
	ifstream fin("savegame.txt");

	if (!fin.is_open()) {
		return false;
	}

	rows = 8;
	cols = 10;

	if (!(fin >> score >> lives)) {
		return false;
	}

	if (lives <= 0) {
		return false;
	}

	for (int i = 0; i < rows; i++) {
		for (int j = 0; j < cols; j++) {
			if (!(fin >> bricks[i][j])) {
				return false;
			}
		}
	}
	gamestart = false;
	won = false;
	gamestarted = true;
	dx = 0;
	dy = 0;
	paddleX = initial_paddleX;
	ballX = initial_ballX;
	ballY = initial_ballY;
	power = false;
	powerup = '\0';
	wideactive = false;
	widetimer = 0;
	paddle.setSize({ PADDLE_WIDTH, PADDLE_HEIGHT });

	initialiseObjects();
	return true;
}

bool allBricksDestroyed() //checks if all bricks destroyed or not
{
	for (int i = 0; i < rows; i++) {
		for (int j = 0; j < cols; j++) {
			if (bricks[i][j])
				return false;
		}
	}
	return true;
}

void spawnpowerup(float x, float y) //The bonus task for 5 number ;) Spawns a powerup at the given coordinates with a 20% chance. The powerup can be either a wide paddle or an extra life.
{
	if (!power) {
		int temp = rand() % 5;
		if (temp == 3) {
			temp = rand() % 2;

			if (temp)
				powerup = 'W';
			else
				powerup = '+';
			power = true;
			powerx = x;
			powery = y;
		}


	}
}
void updatewidepaddle() //The first power-up for bonus task. Updates the wide paddle powerup if it is active. It decreases the timer and resets the paddle size when the timer runs out.
{
	if (wideactive) {
		widetimer--;

		if (widetimer <= 0) {
			wideactive = false;
			widetimer = 0;
			paddle.setSize({ PADDLE_WIDTH, PADDLE_HEIGHT });

			if (paddleX > 500)
				paddleX = 500;
		}
	}
}
void applypowerup() //it is a function which applies the powerup when the paddle collides with it. If the powerup is a wide paddle, it activates the wide paddle effect and sets the timer. If it's an extra life, it increases the player's lives.
{
	if (powerup == 'W') {
		wideactive = true;
		widetimer = 600;
		paddle.setSize({ WIDE_PADDLE_WIDTH, PADDLE_HEIGHT });

	}
	else
		lives++;
}
void updatepowerup() //it updates powers for padel. it checks for collision with the paddle and deactivates the powerup if it goes off-screen. It also moves the powerup downwards if it is active and not colliding with the paddle.
{
	if (!power)
		return;
	bool collision = (powerx + 25 >= paddleX) && (powerx < paddleX + PADDLE_WIDTH) && powery + 20 >= PADDLE_Y && powery <= PADDLE_Y+PADDLE_HEIGHT;
	if (wideactive)
		collision = (powerx + 25 >= paddleX) && (powerx < paddleX + WIDE_PADDLE_WIDTH) && powery + 20 >= PADDLE_Y && powery <= PADDLE_Y+PADDLE_HEIGHT;
	if (powery <= HEIGHT && !collision) {
		powery += 3;
	}

	if (collision) {
		applypowerup();
		power = false;
	}
	if (powery > 700)
		power = false;

}

void drawPowerUp(RenderWindow& window)
{
	if (power) {
		powerShape.setPosition({ powerx, powery });

		Color c = (powerup == 'W') ? mk(60, 255, 130) : mk(70, 150, 255);
		float pulse = 0.5f + 0.5f * sin(fxNow * 8.f);

		fxGlow(window, powerx + 12.5f, powery + 10.f, 30.f + 6.f * pulse, mk(c.r, c.g, c.b, 150), 8);
		fxRoundRect(window, powerx - 1, powery - 1, 27, 22, 9, fxLerp(c, mk(0, 0, 0), 0.5f));
		fxGradRect(window, powerx + 2, powery + 2, 21, 16,
			fxLerp(c, mk(255, 255, 255), 0.5f), fxLerp(c, mk(0, 0, 0), 0.2f));
		fxText(window, string(1, powerup), 16, powerx + 7.f, powery - 1.f,
			Color::White, mk(0, 0, 0, 160), 1.f, false);

		if (fxRnd() < 0.5f)
			fxBurst(powerx + 12.f, powery + 10.f, c, 1, 40.f);
	}
}

void fxDrawPaddle(RenderWindow& w) {
	Vector2f p = paddle.getPosition();
	Vector2f s = paddle.getSize();
	Color c1 = wideactive ? mk(150, 255, 180) : mk(120, 235, 255);
	Color c2 = wideactive ? mk(20, 160, 80) : mk(40, 90, 230);

	for (int i = 5; i >= 1; i--)
		fxRoundRect(w, p.x - i * 2.5f, p.y - i * 1.5f, s.x + i * 5.f, s.y + i * 3.f, 7 + i,
			mk(c2.r, c2.g, c2.b, 16));

	fxRoundRect(w, p.x, p.y, s.x, s.y, 7, fxLerp(c2, mk(0, 0, 0), 0.5f));
	fxGradRect(w, p.x + 4, p.y + 2, s.x - 8, s.y - 4, c1, c2);
	RectangleShape hi({ s.x - 18, 2.f });
	hi.setPosition({ p.x + 9, p.y + 3 });
	hi.setFillColor(mk(255, 255, 255, 150));
	w.draw(hi);

	// glowing end-caps
	fxGlow(w, p.x + 7, p.y + s.y / 2, 12, mk(c1.r, c1.g, c1.b, 160), 5);
	fxGlow(w, p.x + s.x - 7, p.y + s.y / 2, 12, mk(c1.r, c1.g, c1.b, 160), 5);

	// energy bar when the wide power-up is active
	if (wideactive) {
		RectangleShape bar({ (s.x - 10) * widetimer / 600.f, 3.f });
		bar.setPosition({ p.x + 5, p.y + s.y + 5 });
		bar.setFillColor(mk(100, 255, 150, 190));
		w.draw(bar, RenderStates(BlendAdd));
	}
}

void fxDrawBall(RenderWindow& w) {
	Vector2f bp = ball.getPosition();
	Vector2f ctr = { bp.x + 6.f, bp.y + 6.f };

	if (gamestart) {
		if (!fxTrail.empty()) {
			float ddx = ctr.x - fxTrail.back().x, ddy = ctr.y - fxTrail.back().y;
			if (ddx * ddx + ddy * ddy > 2500.f) fxTrail.clear();
		}
		fxTrail.push_back(ctr);
		if (fxTrail.size() > 14) fxTrail.pop_front();
	}
	else fxTrail.clear();

	CircleShape t(6.f);
	for (size_t i = 0; i < fxTrail.size(); i++) {
		float k = (float)(i + 1) / fxTrail.size();
		float r = 6.f * k;
		t.setRadius(r);
		t.setOrigin({ r, r });
		t.setPosition(fxTrail[i]);
		t.setFillColor(mk(255, 170, 70, (int)(110 * k)));
		w.draw(t, RenderStates(BlendAdd));
	}

	fxGlow(w, ctr.x, ctr.y, 24.f, mk(255, 220, 140, 170), 8);
	CircleShape core(6.f);
	core.setOrigin({ 6.f, 6.f });
	core.setPosition(ctr);
	core.setFillColor(mk(255, 255, 255));
	core.setOutlineThickness(1.5f);
	core.setOutlineColor(mk(255, 200, 90));
	w.draw(core);
	CircleShape spec(2.f);
	spec.setOrigin({ 2.f, 2.f });
	spec.setPosition({ ctr.x - 2.f, ctr.y - 2.f });
	spec.setFillColor(mk(255, 255, 255, 230));
	w.draw(spec);
}

void drawGameOver(RenderWindow& window) {
	fxTick();
	audioTick();
	fxTrackBricks(false);

	window.clear(Color(20, 20, 35));
	fxBackground(window);

	// falling confetti on win, embers on lose
	RectangleShape cf;
	for (int i = 0; i < 70; i++) {
		float x = fmodf(i * 83.17f + 30.f * sin(fxNow + i), 600.f);
		float y = won ? fmodf(i * 41.3f + fxNow * (60.f + (i % 5) * 25.f), 720.f)
			: 720.f - fmodf(i * 41.3f + fxNow * (30.f + (i % 5) * 15.f), 720.f);
		cf.setSize({ 5.f, 8.f });
		cf.setOrigin({ 2.5f, 4.f });
		cf.setRotation(degrees(fxNow * 180.f + i * 40.f));
		cf.setPosition({ x, y });
		Color col = won ? fxBrickColor(1 + i % 3) : mk(255, 120 + (i % 4) * 25, 40);
		cf.setFillColor(mk(col.r, col.g, col.b, 190));
		window.draw(cf, RenderStates(BlendAdd));
	}

	Color accent = won ? mk(80, 255, 140) : mk(255, 60, 90);
	fxGlow(window, 300, 230, 260, mk(accent.r, accent.g, accent.b, 90), 10);

	// panel
	fxRoundRect(window, 60, 130, 480, 380, 22, mk(accent.r, accent.g, accent.b, 60));
	fxRoundRect(window, 64, 134, 472, 372, 20, mk(14, 14, 34, 235), mk(accent.r, accent.g, accent.b, 200), 2.f);

	float bob = 4.f * sin(fxNow * 2.f);
	fxGlowText(window, won ? "YOU WIN!" : "GAME OVER", 58, 175.f + bob, accent, accent);

	fxText(window, "FINAL SCORE", 18, 0, 300.f, mk(160, 170, 220), mk(0, 0, 0, 120), 1.f, true, false);
	fxText(window, to_string(score), 52, 0, 325.f, Color::White, accent, 2.f, true);

	int a = (int)(150 + 105 * sin(fxNow * 4.f));
	fxText(window, "Press ENTER to return to MENU", 22, 0, 440.f, mk(255, 230, 90, a), mk(0, 0, 0, 160), 1.f, true);

	window.display();
}

void handleinput(RenderWindow& window) //gets input from the user and updates the game and stats state accordingly
{

	while (const optional event = window.pollEvent()) {

		if (event->is<Event::Closed>()) //if the user closes the window, the game will close
			window.close();

		if (const auto* key = event->getIf<Event::KeyPressed>()) //if the user presses a key, it processes the key
		{

			switch (gamestate) {

			case MENU: //the functions inside this switch are only for the menu of the game
			{

				if (key->code == Keyboard::Key::Down || key->code == Keyboard::Key::S) //if the key pressed is down or S, it moves the selected option down
				{

					selectedOption++;

					if (selectedOption > 2) //the total number of buttons on menu is 3, so it rounds off to 0 if the selected option is greater than 2
						selectedOption = 0;
				}

				if (key->code == Keyboard::Key::Up ||
					key->code == Keyboard::Key::W) // if the key pressed is up or W, it moves the selected option up
				{

					selectedOption--;

					if (selectedOption < 0) //it rounds off to 2 if the selected option is less than 0
						selectedOption = 2;
				}
				if (key->code == Keyboard::Key::Enter) //if the key pressed is enter, it calls the relative function
				{
					if (selectedOption == 0) //if the selected option is 0, it starts a new game
					{
						newgame();
					}
					else if (selectedOption == 1) //if the selected option is 1, it loads the game from the savegame.txt file and continues where the last game was left off
					{
						if (loadgame()) // if there is a savegame.txt file, it loads the game and continues where the last game was left off. If there is no savegame.txt file, it shows a message saying "No saved game found"
						{
							showNosave = false;
							gamestate = PLAYING;
						}
						else {
							showNosave = true;
						}
					}
					else if (selectedOption == 2) //if the selected option is 2, it closes the game
					{
						window.close();
					}

				}
				break;
			}

			case PLAYING: //this case is for in-game functions. It checks for the escape key to save the game and return to the menu, and the space key to start the game if it hasn't started yet.
			{
				if (key->code == Keyboard::Key::Escape) //if escape is pressed, it saves the game and returns to the menu
				{
					savegame();
					gamestate = MENU;
					selectedOption = 0;
				}


				if (!gamestart &&
					key->code == Keyboard::Key::Space) // if the game hasn't started yet and the space key is pressed, it starts the game
				{
					gamestart = true;
				}
				break;
			}

			case GAMEOVER: //this case is for when the game is over. It checks for the enter key to return to the menu.
			{
				if (key->code == Keyboard::Key::Enter) {
					gamestate = MENU;
					selectedOption = 0;
				}
				break;
			}

			}
		}
	}
}

void update() //updates the game status. It updates the powerups (bonus content), moves the ball, checks for collisions with bricks and the paddle, and updates the game state accordingly
{

	updatepowerup();
	updatewidepaddle();

	ballX += dx;

	if (brickcollision()) //if the ball hits a brick and updates the brick accordingly in the horizontal direction
	{
		ballX -= dx;
		dx = -dx;
	}


	ballY += dy;

	if (brickcollision()) //if the ball hits a brick and updates the brick accordingly in the vertical direction
	{
		ballY -= dy;
		dy = -dy;
	}

	if (allBricksDestroyed()) // if all bricks are destroyed, it sets the game state to GAMEOVER and sets the won to true. It also clears the savegame.txt file.
	{
		won = true;
		gamestate = GAMEOVER;
		ofstream out("savegame.txt", ios::trunc);
		out.close();
	}

	paddle.setPosition({ (float)paddleX, 650.f });
	if (!gamestart) // if the game hasn't started yet, it sets the ball position to be on top of the paddle
		ballX = paddleX + 44;

	if (ballX < 0 || ballX > WIDTH-BALL_SIZE) // if the ball hits the left or right wall, it reverses the horizontal direction of the ball
	{
		dx = -dx;
		if (ballX < 0)
			ballX = 0;
		if (ballX > WIDTH-BALL_SIZE)
			ballX = WIDTH-BALL_SIZE;
	}

	if (ballY < 50) // if the ball hits the top wall, it reverses the vertical direction of the ball
	{
		dy = -dy;
		ballY = 50;
	}

	if (ballX < 0) // if the ball hits the left wall, it sets the ball position to be on the left wall so that it doesn't go out of bounds
		ballX = 0;
	if (ballX > WIDTH-BALL_SIZE) // same as above but it is for the right wall
		ballX = WIDTH-BALL_SIZE;
	if (!wideactive) // if the wide paddle powerup is not active, it checks for collision with the normal paddle
	{
		if (dy > 0 && (ballY + BALL_RADIUS >= PADDLE_Y && ballY <= (PADDLE_Y+PADDLE_HEIGHT)) && 
			(ballX >= paddleX - BALL_RADIUS && ballX <= paddleX + PADDLE_WIDTH))
		{
			dy = -5;
			ballY = initial_ballY;
			int part = (ballX + BALL_RADIUS - paddleX) * 4 / PADDLE_WIDTH;

			if (part < 0)
				part = 0;
			if (part > 3)
				part = 3;
			if (part == 0)
				dx = -6;
			else if (part == 1)
				dx = -3;
			else if (part == 2)
				dx = 3;
			else if (part == 3)
				dx = 6;
		}
	}
	else // if the key pressed is up or W, it moves the selected option up
	{
		if (dy > 0 && (ballY + BALL_RADIUS >= PADDLE_Y && ballY <= (PADDLE_Y+PADDLE_HEIGHT)) &&
			(ballX >= paddleX - BALL_RADIUS && ballX <= paddleX + WIDE_PADDLE_WIDTH)) {

			dy = -5;
			ballY = 638;

			int part = (ballX + 6 - paddleX) * 4 / WIDE_PADDLE_WIDTH;

			if (part < 0)
				part = 0;
			if (part > 3)
				part = 3;
			if (part == 0)
				dx = -6;
			else if (part == 1)
				dx = -3;
			else if (part == 2)
				dx = 3;
			else if (part == 3)
				dx = 6;
		}
	}


	ball.setPosition({ (float)ballX, (float)ballY });
	if (ballY > 700) // if the ball goes below the bottom of the screen, it decreases the player's lives by 1 and resets the game state accordingly. If the player has no lives left, it sets the game state to GAMEOVER and clears the savegame.txt file.
	{
		lives--;

		if (lives <= 0) {
			lives = 0;
			gamestate = GAMEOVER;

			ofstream out("savegame.txt", ios::trunc);
			out.close();

			return;
		}

		gamestart = false;
		gamestarted = true;
		dx = 0;
		dy = 0;
		ballX = initial_ballX;
		ballY = initial_ballY;
	}
}

void draw(RenderWindow& window) {
	fxTick();
	audioTick();
	window.clear();
	fxBackground(window);
	fxTrackBricks(true);

	// glowing side walls
	fxGradRect(window, 0, 50, 3, 650, mk(90, 120, 255, 90), mk(90, 120, 255, 0));
	fxGradRect(window, 597, 50, 3, 650, mk(90, 120, 255, 90), mk(90, 120, 255, 0));

	// HUD
	RectangleShape hud({ 600.f, 50.f });
	hud.setFillColor(Color(40, 40, 70));
	fxGradRect(window, 0, 0, 600, 50, mk(48, 40, 100), mk(20, 18, 48));
	fxGradRect(window, 0, 48, 600, 2, mk(90, 220, 255, 230), mk(180, 90, 255, 230));
	fxGlow(window, 300, 50, 300, mk(110, 130, 255, 40), 3);

	drawbricks(window);

	fxUpdateDrawParticles(window);
	fxDrawPaddle(window);
	fxDrawBall(window);
	drawPowerUp(window);

	scoreText.setString("Score: " + to_string(score));
	livesText.setString("x" + to_string(lives));
	livesText.setPosition({ 478.f, 15.f });

	Text sh = scoreText;
	sh.setFillColor(mk(0, 0, 0, 160));
	sh.setPosition({ 12.f, 17.f });
	window.draw(sh);
	window.draw(scoreText);

	float beat = 1.f + 0.08f * sin(fxNow * 6.f);
	fxGlow(window, 458.f, 26.f, 18.f, mk(255, 60, 100, 110), 5);
	fxHeart(window, 458.f, 24.f, 26.f * beat, mk(255, 70, 110));
	window.draw(livesText);

	if (!gamestart) {
		int a = (int)(150 + 105 * sin(fxNow * 5.f));
		fxText(window, "PRESS SPACE TO LAUNCH", 20, 0, 560.f, mk(255, 235, 120, a), mk(0, 0, 0, 160), 1.5f, true);
		fxText(window, "A / D  or  < >  to move   |   ESC to save & quit", 14, 0, 590.f,
			mk(170, 180, 230, 170), mk(0, 0, 0, 120), 1.f, true, false);
	}

	window.display();
}

void drawMenu(RenderWindow& window) {
	fxTick();
	audioTick();
	fxTrackBricks(false);

	window.clear(Color(20, 25, 40));
	fxBackground(window);

	titleText.setString("BLOCK BUSTER");
	titleText.setCharacterSize(55);
	titleText.setFillColor(Color::White);
	titleText.setPosition({ 95.f, 130.f });

	// animated, colour-shifting glowing title (same string/size as before)
	Color tc = mk((int)(200 + 55 * sin(fxNow)), (int)(215 + 40 * sin(fxNow * 1.3f + 1.f)), 255);
	fxGlowText(window, "BLOCK BUSTER", 55, 125.f + 5.f * sin(fxNow * 1.5f), tc, mk(90, 150, 255));

	// decorative bobbing brick row + bouncing ball
	for (int i = 0; i < 10; i++) {
		float yy = 225.f + 7.f * sin(fxNow * 2.f + i * 0.6f);
		Color col = fxBrickColor(1 + i % 3);
		float xx = 30.f + i * 54.f;
		fxRoundRect(window, xx - 2, yy - 2, 50, 20, 6, mk(col.r, col.g, col.b, 40));
		fxRoundRect(window, xx, yy, 46, 16, 4, fxLerp(col, mk(0, 0, 0), 0.4f));
		fxGradRect(window, xx + 2, yy + 2, 42, 12, fxLerp(col, mk(255, 255, 255), 0.35f), fxLerp(col, mk(0, 0, 0), 0.2f));
	}
	float bx = 300.f + 230.f * sin(fxNow * 1.7f);
	float by = 300.f - fabsf(34.f * sin(fxNow * 3.4f));
	fxGlow(window, bx, by, 20.f, mk(255, 220, 140, 160), 7);
	CircleShape db(6.f);
	db.setOrigin({ 6.f, 6.f });
	db.setPosition({ bx, by });
	window.draw(db);

	if (showNosave) {
		fxText(window, "No saved game", 22, 0, 550.f, mk(255, 90, 110), mk(0, 0, 0, 170), 1.5f, true);
	}

	string options[3] = {
		"NEW GAME",
		"CONTINUE",
		"EXIT"
	};

	for (int i = 0; i < 3; i++) {

		menuOptions[i].setString(options[i]);
		menuOptions[i].setCharacterSize(30);
		menuOptions[i].setStyle(Text::Bold);

		float oy = 330.f + i * 65.f;
		FloatRect b = menuOptions[i].getLocalBounds();
		float ox = 300.f - b.size.x / 2.f - b.position.x;
		menuOptions[i].setPosition({ ox, oy });

		if (i == selectedOption) {
			float pulse = 0.5f + 0.5f * sin(fxNow * 6.f);
			fxGlow(window, 300.f, oy + 21.f, 150.f, mk(255, 210, 60, 70), 6);
			fxRoundRect(window, 120, oy - 4, 360, 50, 14, mk(255, 200, 60, 70));
			fxRoundRect(window, 122, oy - 2, 356, 46, 12, mk(30, 26, 60, 235), mk(255, 220, 90, (int)(170 + 80 * pulse)), 2.f);
			fxText(window, ">", 30, 140.f + 6.f * pulse, oy, mk(255, 220, 90), mk(0, 0, 0, 120), 1.f, false);
			fxText(window, "<", 30, 438.f - 6.f * pulse, oy, mk(255, 220, 90), mk(0, 0, 0, 120), 1.f, false);
			menuOptions[i].setFillColor(Color::Yellow);
			menuOptions[i].setOutlineColor(mk(120, 70, 0, 200));
			menuOptions[i].setOutlineThickness(1.5f);
		}
		else {
			fxRoundRect(window, 140, oy - 2, 320, 46, 12, mk(255, 255, 255, 10), mk(150, 160, 255, 60), 1.f);
			menuOptions[i].setFillColor(mk(190, 195, 235));
			menuOptions[i].setOutlineColor(mk(0, 0, 0, 150));
			menuOptions[i].setOutlineThickness(1.f);
		}

		window.draw(menuOptions[i]);
	}

	fxText(window, "W / S  or  UP / DOWN  to choose    |    ENTER to select", 15, 0, 650.f,
		mk(160, 170, 220, 190), mk(0, 0, 0, 120), 1.f, true, false);

	window.display();
}


int main() {

	srand(time(0));

	RenderWindow window(VideoMode({ WIDTH,HEIGHT }), "Block Buster");
	if (!font.openFromFile("arial.ttf")) {
		cout << "Font loading failed.";
		return 1;
	}

	scoreText.setCharacterSize(24);
	scoreText.setStyle(Text::Bold);
	scoreText.setFillColor(mk(255, 245, 210));
	scoreText.setOutlineColor(mk(0, 0, 0, 180));
	scoreText.setOutlineThickness(1.5f);
	scoreText.setPosition({ 10.f, 15.f });

	livesText.setCharacterSize(24);
	livesText.setStyle(Text::Bold);
	livesText.setFillColor(mk(255, 200, 215));
	livesText.setOutlineColor(mk(0, 0, 0, 180));
	livesText.setOutlineThickness(1.5f);
	livesText.setPosition({ 450.f, 15.f });
	window.setFramerateLimit(60);

	initialiseObjects();

	while (window.isOpen()) {

		handleinput(window);
		switch (gamestate) {
		case MENU: {
			drawMenu(window);
			break;
		}
		case PLAYING: {
			if (gamestart && gamestarted)
				initialmoveball(dx, dy);
			movePaddle();
			update();
			draw(window);
			break;
		}
		case GAMEOVER: {
			drawGameOver(window);
			break;
		}
		}

	}

	return 0;
}
