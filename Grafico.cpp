#include "raylib.h"
#include "Archivos.h"
#include "Draft.h"
#include <algorithm>
#include <cmath>
#include <cctype>
#include <string>
#include <vector>
#include <exception>

using namespace std;

#include "Presentacion2D.h"

static string lower(string s) {
    for (char&c:s)c = char(tolower((unsigned char)c));
    return s;
}

static Vector2 spot(int i, int x, int y, int w, int h, bool away = false) {
    static const float xs[] ={.08f, .25f, .25f, .25f, .25f, .43f, .53f, .62f, .78f, .85f, .78f};
    static const float ys[] ={.5f, .12f, .88f, .38f, .62f, .5f, .32f, .68f, .15f, .5f, .85f};
    float a = xs[i % 11];
    return {x + w*(away ? 1 - a:a), y + h*ys[i % 11]};
}

#include "Simulacion2D.h"
// The engine's defensive slots differ from Equipo::titulares ordering.
static int rosterSlot(int visual) {
    static const int slots[] ={0, 1, 4, 2, 3, 5, 6, 7, 8, 9, 10};
    return slots[visual];
}

static const Jugador* visualPlayer(const Equipo& e, int visual) {
    int slot = rosterSlot(visual);
    if (slot >= int(e.titulares.size()))return nullptr;
    int i = e.titulares[slot];
    return i >= 0 && i<int(e.player.size()) ? &e.player[i]:nullptr;
}

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 800, "Football Manager 2D | Season Edition");
    SetWindowMinSize(800, 500);
    SetTargetFPS(60);
    initFont();
    RenderTexture2D frame = LoadRenderTexture(1280, 800);
    SetTextureFilter(frame.texture, TEXTURE_FILTER_BILINEAR);
    InitAudioDevice();
    audio = IsAudioDeviceReady();
    if (audio) {
        clickSound = tone(520, .09f);
        goalSound = stadiumSound(true);
        whistleSound = tone(1850, .32f);
        crowdSound = stadiumSound(false);
        SetSoundVolume(crowdSound, .65f);
    }

    mt19937 rng(random_device{}());
    Liga l("Premier League");
    bool active = false, playing = false;
    int page = 0, selected = -1, rival = 0, history = 0, scroll = 0;
    string name, status;
    bool paused = false;
    int speed = 1;
    float goalFlash = 0;
    Partido match{};
    Replay replay;
    bool running = true;
    bool dirty = false;
    int exitRequest = 0;
    SetExitKey(KEY_NULL);
    while (running) {
        if (WindowShouldClose()) {
            if (!active || !dirty) break;
            exitRequest = 2;
        }
        if (IsKeyPressed(KEY_F11))ToggleFullscreen();
        const bool modalAtStart = exitRequest != 0;
        uiBlocked = modalAtStart;
        float zoom = min(GetScreenWidth() / 1280.f, GetScreenHeight() / 800.f);
        zoom = max(zoom, .01f);
        int ox = int((GetScreenWidth() - 1280*zoom) / 2), oy = int((GetScreenHeight() - 800*zoom) / 2);
        SetMouseOffset(-ox, -oy);
        SetMouseScale(1.f / zoom, 1.f / zoom);
        ambience(playing && !modalAtStart);
        BeginTextureMode(frame);
        ClearBackground(bg);
        DrawRectangleGradientV(0, 0, 1280, 800,{14, 25, 42, 255}, bg);
        try {
            if (!active) {
                DrawRectangle(60, 65, 6, 235, accent);
                txt("SEASON EDITION  /  2D", 90, 65, 18, accent);
                txt("FOOTBALL", 90, 100, 67, ink);
                txt("MANAGER", 90, 178, 77, accent);
                txt("Build your club. Dominate the league.", 94, 280, 25, muted);
                tile(695, 90, 530, 590);
                pitch(720, 120, 480, 530);
                for (int i = 0; i<11; i++) {
                    auto p = spot(i, 720, 120, 480, 530);
                    p.x = min(p.x, 945.f);
                    auto q = spot(i, 720, 120, 480, 530, true);
                    q.x = max(q.x, 975.f);
                    shirt(p, Color{48, 151, 228, 255}, i + 1);
                    shirt(q, Color{220, 76, 102, 255}, i + 1);
                }
                txt("Your club name", 95, 360, 22);
                tile(95, 400, 510, 54);
                int c;
                while ((c = GetCharPressed())>0)if (c >= 32 && c<127 && name.size()<30)name += char(c);
                if (IsKeyPressed(KEY_BACKSPACE) && !name.empty())name.pop_back();
                txt(name.empty() ? "Type here...":name, 110, 417, 22, name.empty() ? muted:ink);
                if (button("New game", 95, 480, 510, 52)) {
                    if (name.find_first_not_of(' ') == string::npos)status = "Enter a club name.";
                    else {
                        Liga fresh = cargarBase();
                        bool valid = true;
                        for (auto&e:fresh.teams)if (lower(e.obtenerNombre()) == lower(name))valid = false;
                        if (!valid)status = "That club already exists.";
                        else {
                            fresh.usuario = int(fresh.teams.size());
                            fresh.agregarEquipo(crearDraft(name, cargarDraft(), rng));
                            fresh.generarCalendario();
                            l = move(fresh);
                            active = true;
                            dirty = true;
                            page = 1;
                            status = "Draft complete: 22 players.";
                        }
                    }
                }
                if (button("Load game", 95, 545, 510, 52)) {
                    l = cargar(rng);
                    active = true;
                    dirty = false;
                    page = 0;
                    status = "Game loaded.";
                }
                if (button("Exit", 95, 610, 510, 45))running = false;
                txt(cut(status, 600), 95, 680, 18, accent);
                txt("F11  Fullscreen    |    Resizable window", 95, 748, 16, muted);
            } else {
                auto&e = l.teams.at(l.usuario);
                DrawRectangleGradientV(0, 0, 230, 800,{24, 39, 59, 255},{14, 23, 38, 255});
                DrawRectangle(228, 0, 2, 800, edge);
                txt("FM / 2D", 20, 18, 30, accent);
                crest(e.obtenerNombre(), 18, 55, 38, clubColor(e.obtenerNombre()));
                txt(cut(e.obtenerNombre(), 155, 16), 65, 67, 16);
                vector<string> tabs ={"Home", "Squad / tactics", "Standings", "Fixtures", "Top scorers", "Assists", "Rival clubs", "2D Match"};
                for (int i = 0; i<int(tabs.size());++i)if (button(tabs[i], 12, 112 + i*49, 206, 43, page == i)) {
                    if (!playing) {
                        page = i;
                        scroll = 0;
                        selected = -1;
                    }
                }
                if (button("Save game", 12, 530, 206, 43) && !playing) {
                    guardar(l, rng);
                    dirty = false;
                    status = "Game saved.";
                }
                if (button(soundOn ? "Sound: ON":"Sound: OFF", 12, 580, 206, 43))soundOn = !soundOn;
                if (button("Main menu", 12, 630, 206, 43)) {
                    if (dirty) exitRequest = 1;
                    else {
                        active = false;
                        playing = false;
                        status.clear();
                    }
                }
                if (button("Exit game", 12, 680, 206, 35)) {
                    if (dirty) exitRequest = 2;
                    else running = false;
                }
                txt("Matchday "+to_string(l.jornada) +" / "+to_string(l.calendario.size()), 20, 723, 16, muted);
                if (!l.calendario.empty()) {
                    DrawRectangleRounded({20, 747, 190, 7}, 1, 4, edge);
                    float progress = clamp(float(l.jornada) / float(l.calendario.size()), 0.f, 1.f);
                    if (progress>0)DrawRectangleRounded({20, 747, 190*progress, 7}, 1, 4, accent);
                }
                txt("F11  Fullscreen", 20, 759, 14, muted);
                txt(tabs[page], 255, 22, 32);
                line(255, 66, 1250, 66);
                txt(cut(status, 990), 255, 765, 18, accent);
                if (page == 0) {
                    auto order = l.clasificacion();
                    int rank = int(find(order.begin(), order.end(), l.usuario) - order.begin()) + 1;
                    tile(270, 85, 970, 115);
                    crest(e.obtenerNombre(), 288, 101, 82, clubColor(e.obtenerNombre()));
                    txt("YOUR CLUB  /  SEASON", 392, 102, 17, muted);
                    txt(cut(e.obtenerNombre(), 790, 38), 390, 131, 38);
                    metric("POSITION", rank, 270, 220, 225);
                    metric("POINTS", e.puntos(), 515, 220, 225);
                    metric("WINS", e.pg, 760, 220, 225);
                    metric("GOALS", e.gf, 1005, 220, 225);
                    e.calcularPromedios();
                    tile(270, 353, 960, 76);
                    strength("ATTACK", int(e.obtenerAtaque()), 290, 365, 280);
                    strength("MIDFIELD", int(e.obtenerMediocampo()), 610, 365, 280);
                    strength("DEFENCE", int(e.obtenerDefensa()), 930, 365, 280);
                    if (l.jornada<l.calendario.size()) {
                        for (auto p:l.calendario[l.jornada])if (p.local == l.usuario || p.visitante == l.usuario)txt("Next: "+l.teams[p.local].obtenerNombre() +" vs "+l.teams[p.visitante].obtenerNombre(), 270, 440, 24);
                        if (button("Go to match", 270, 510, 350, 58))page = 7;
                        if (button("Simulate full season", 270, 585, 350, 58)) {
                            dirty = true;
                            while (l.avanzar(rng)) {
                            }
                            status = "Season complete.";
                            page = 0;
                        }
                    } else {
                        tile(270, 451, 960, 240, Color{32, 48, 49, 255});
                        trophy(381, 528, 69);
                        txt(order[0] == l.usuario ? "LEAGUE CHAMPIONS":"SEASON COMPLETE", 480, 485, 28, gold);
                        txt(cut(l.teams[order[0]].obtenerNombre(), 725, 39), 480, 528, 39, ink);
                        txt("Champion points: "+to_string(l.teams[order[0]].puntos()) +"  |  Your position: "+to_string(rank), 480, 586, 20, muted);
                        if (button("View final standings", 480, 630, 315, 42))page = 2;
                    }
                }
                if (page == 1) {
                    pitch(270, 110, 520, 610);
                    for (int i = 0; i<11;++i) {
                        const Jugador* j = visualPlayer(e, i);
                        if (!j)continue;
                        auto p = spot(i, 270, 110, 520, 610);
                        int x = clamp(int(p.x) - 31, 272, 724), y = int(p.y) - 20;
                        Color rc = ratingColor(j->media);
                        tile(x, y, 62, 39, Color{12, 30, 40, 240});
                        DrawRectangle(x + 3, y + 5, 3, 29, rc);
                        centered(to_string(j->media), x + 32, y + 4, 21, rc);
                        centered(positionLabel(j->posicion), x + 32, y + 24, 12, muted);
                        string label = cut(shortName(j->name), 94, 13);
                        int lx = clamp(int(p.x) - tw(label, 13) / 2, 271, 786 - tw(label, 13));
                        txt(label, lx, y + 44, 13, ink);
                    }
                    txt("Select a starter and a sub in the same position", 810, 82, 16, muted);
                    for (int i = 0; i<int(e.player.size());++i) {
                        auto&j = e.player[i];
                        bool t = find(e.titulares.begin(), e.titulares.end(), i) != e.titulares.end();
                        bool clicked = button(string(t ? "XI  ":"S  ") + positionLabel(j.posicion) +"  "+cut(j.name, 265, 16), 810, 110 + i*28, 445, 26, selected == i);
                        DrawRectangleRounded({1198.f, float(113 + i*28), 48, 20}, .4f, 4, ratingColor(j.media));
                        centered(to_string(j.media), 1222, 114 + i*28, 16, bg);
                        if (clicked) {
                            if (t)selected = i;
                            else if (selected >= 0) {
                                bool changed = e.cambiar(selected, i);
                                if (changed) dirty = true;
                                status = changed ? "Lineup updated." : "Positions do not match.";
                                selected = -1;
                            } else status = "Select a starter first.";
                        }
                    }
                }
                if (page == 2) {
                    txt("#    CLUB", 270, 90, 20, muted);
                    const char* headers[] ={"P", "W", "D", "L", "GF", "GA", "GD", "PTS"};
                    for (int k = 0; k<8; k++)txt(headers[k], 680 + k*70, 90, 18, muted);
                    int n = 0;
                    for (int id:l.clasificacion()) {
                        auto&t = l.teams[id];
                        int y = 120 + n*30;
                        DrawRectangle(260, y, 990, 28, id == l.usuario ? Color{20, 73, 61, 255}:n % 2 ? panel:Color{14, 25, 40, 255});
                        if (n<4 || n >= int(l.teams.size()) - 3)DrawRectangle(260, y, 4, 28, n<4 ? accent:Color{210, 91, 102, 255});
                        txt(to_string(n + 1), 270, y + 5, 18);
                        crest(t.obtenerNombre(), 309, y + 3, 22, clubColor(t.obtenerNombre()));
                        txt(cut(t.obtenerNombre(), 315), 343, y + 5, 18);
                        int vals[] ={t.pj, t.pg, t.pe, t.pp, t.gf, t.gc, t.gf - t.gc, t.puntos()};
                        for (int k = 0; k<8; k++)txt(to_string(vals[k]), 680 + k*70, y + 5, 18, k == 7 ? accent:ink);
                        n++;
                    }
                }
                if (page == 3) {
                    if (button("Previous", 270, 85, 140, 40) && history>0)--history;
                    if (button("Next", 430, 85, 140, 40) && history + 1<int(l.calendario.size()))++history;
                    if (button("Current", 590, 85, 140, 40))history = min(int(l.jornada), int(l.calendario.size()) - 1);
                    txt("Matchday "+to_string(history + 1), 780, 95, 24);
                    int i = 0;
                    for (auto p:l.calendario.at(history)) {
                        int y = 150 + i++*53;
                        tile(270, y, 970, 46);
                        string hn = l.teams[p.local].obtenerNombre(), an = l.teams[p.visitante].obtenerNombre();
                        crest(hn, 286, y + 7, 32, clubColor(hn));
                        txt(cut(hn, 340, 19), 332, y + 12, 19);
                        centered(p.gl<0 ? "VS":to_string(p.gl) +" - "+to_string(p.gv), 755, y + 11, 22, accent);
                        crest(an, 824, y + 7, 32, clubColor(an));
                        txt(cut(an, 330, 19), 870, y + 12, 19);
                    }
                }
                if (page == 4 || page == 5) {
                    vector<const Jugador*> v;
                    for (auto&t:l.teams)for (auto&j:t.player)v.push_back(&j);
                    sort(v.begin(), v.end(), [&](auto a, auto b) {
                        return(page == 4 ? a->goals:a->assists)>(page == 4 ? b->goals:b->assists);
                    });
                    for (int i = 0; i<15 && i<int(v.size());++i) {
                        int y = 95 + i*42;
                        tile(270, y, 970, 38, i == 0 ? Color{44, 52, 52, 255}:i % 2 ? panel:Color{16, 28, 43, 255});
                        txt(to_string(i + 1), 280, y + 9, 18, i == 0 ? gold:muted);
                        txt(cut(v[i]->name, 390), 330, y + 9);
                        crest(v[i]->team, 714, y + 6, 26, clubColor(v[i]->team));
                        txt(cut(v[i]->team, 360), 750, y + 9, 18, muted);
                        centered(to_string(page == 4 ? v[i]->goals:v[i]->assists), 1195, y + 7, 23, i == 0 ? gold:accent);
                    }
                }
                if (page == 6) {
                    for (int i = 0; i<int(l.teams.size());++i)if (button(l.teams[i].obtenerNombre(), 260, 85 + i*32, 300, 30, rival == i)) {
                        rival = i;
                        scroll = 0;
                    }
                    auto&t = l.teams.at(rival);
                    crest(t.obtenerNombre(), 590, 78, 42, clubColor(t.obtenerNombre()));
                    txt(cut(t.obtenerNombre(), 580, 26), 650, 86, 26);
                    scroll = clamp(scroll - (modalAtStart ? 0 : int(GetMouseWheelMove())*3), 0, max(0, int(t.player.size()) - 20));
                    for (int i = scroll; i<int(t.player.size()) && i<scroll + 20;++i) {
                        auto&j = t.player[i];
                        int y = 130 +(i - scroll)*30;
                        DrawRectangle(590, y, 645, 27, i % 2 ? panel:Color{14, 25, 40, 255});
                        txt(positionLabel(j.posicion), 603, y + 4, 17, muted);
                        txt(cut(j.name, 470, 18), 670, y + 4, 18);
                        centered(to_string(j.media), 1202, y + 4, 18, ratingColor(j.media));
                    }
                }
                if (page == 7) {
                    if (!playing) {
                        if (l.jornada<l.calendario.size()) {
                            for (auto p:l.calendario[l.jornada])if (p.local == l.usuario || p.visitante == l.usuario)match = p;
                            txt(l.teams[match.local].obtenerNombre() +" vs "+l.teams[match.visitante].obtenerNombre(), 270, 100, 28);
                            if (button("Play matchday", 270, 155, 240, 50)) {
                                size_t j = l.jornada;
                                l.avanzar(rng);
                                dirty = true;
                                for (auto p:l.calendario[j])if (p.local == l.usuario || p.visitante == l.usuario)match = p;
                                replay.reset(match, rng);
                                playing = true;
                                paused = false;
                                speed = 1;
                                goalFlash = 0;
                                play(whistleSound);
                            }
                        } else {
                            txt("Season complete", 270, 100, 28, accent);
                            if (button("View season summary", 270, 155, 300, 50))page = 0;
                        }
                        if (l.jornada>0) {
                            txt("Last matchday", 270, 245, 24);
                            int i = 0;
                            for (auto p:l.calendario[l.jornada - 1])txt(l.teams[p.local].obtenerNombre() +"   "+to_string(p.gl) +" - "+to_string(p.gv) +"   "+l.teams[p.visitante].obtenerNombre(), 270, 285 + i++*40, 20);
                        }
                    } else {
                        if (!modalAtStart && IsKeyPressed(KEY_SPACE))paused = !paused;
                        int previousGoals = replay.left + replay.right;
                        if (!paused && exitRequest == 0) {
                            float dt = min(GetFrameTime(), .05f);
                            for (int step = 0; step<speed && !replay.done;++step)replay.update(dt);
                        }
                        if (replay.left + replay.right>previousGoals) {
                            play(goalSound);
                            goalFlash = 2.1f;
                        }
                        goalFlash = max(0.f, goalFlash - GetFrameTime());
                        const auto& homeTeam = l.teams[match.local];
                        const auto& awayTeam = l.teams[match.visitante];
                        string hn = homeTeam.obtenerNombre(), an = awayTeam.obtenerNombre();
                        Color homeKit ={48, 139, 226, 255}, awayKit ={215, 66, 94, 255};
                        tile(270, 75, 980, 49);
                        crest(hn, 283, 82, 35, homeKit);
                        txt(cut(hn, 300, 20), 332, 90, 20);
                        DrawRectangleRounded({664, 80, 182, 39}, .24f, 6,{7, 15, 25, 255});
                        centered(to_string(replay.left) +"  -  "+to_string(replay.right), 755, 84, 29, ink);
                        crest(an, 860, 82, 35, awayKit);
                        txt(cut(an, 235, 20), 905, 90, 20);
                        txt(to_string(int(replay.minute())) +"'", 1190, 90, 23, accent);
                        txt("SHOTS  "+to_string(replay.shots[0]) +" - "+to_string(replay.shots[1]), 282, 131, 16, muted);
                        txt("CORNERS  "+to_string(replay.corners[0]) +" - "+to_string(replay.corners[1]), 570, 131, 16, muted);
                        txt("THROW-INS  "+to_string(replay.throws[0]) +" - "+to_string(replay.throws[1]), 905, 131, 16, muted);
                        pitch(280, 155, 950, 530);
                        int ownerSide = replay.possessionSide(), ownerSlot = replay.possessionPlayer();
                        for (int a = 0; a<2;++a)for (int i = 0; i<11;++i) {
                            Color jersey = i == 0 ?(a ? Color{161, 115, 224, 255}:Color{240, 188, 66, 255}):(a ? awayKit:homeKit);
                            shirt(replay.players[a][i], jersey, i + 1, a == ownerSide && i == ownerSlot);
                        }
                        DrawEllipse(int(replay.ball.x + 2), int(replay.ball.y + 4), 7, 4,{0, 0, 0, 100});
                        DrawCircleV(replay.ball, 6.5f, WHITE);
                        DrawCircleLines(int(replay.ball.x), int(replay.ball.y), 6.5f,{35, 43, 54, 255});
                        DrawPoly(replay.ball, 5, 2.8f, 0, DARKGRAY);
                        if (ownerSide >= 0 && ownerSlot >= 0) {
                            const Jugador* j = visualPlayer(ownerSide ? awayTeam:homeTeam, ownerSlot);
                            if (j)nameTag(shortName(j->name), replay.players[ownerSide][ownerSlot]);
                        }
                        if (goalFlash>0) {
                            DrawRectangleRounded({545, 170, 420, 64}, .25f, 8,{11, 24, 39, 225});
                            centered("GOAL!", 755, 180, 39, gold);
                        }
                        if (paused) {
                            DrawRectangleRounded({655, 390, 200, 60}, .2f, 8,{9, 18, 28, 230});
                            centered("PAUSED", 755, 409, 23, ink);
                        }
                        bool skip = button("Skip match", 270, 703, 164, 42);
                        if (button(paused ? "Resume":"Pause", 444, 703, 115, 42, paused))paused = !paused;
                        if (button("x"+to_string(speed), 569, 703, 85, 42))speed = speed == 1 ? 2:speed == 2 ? 4:1;
                        txt(cut(replay.label(), 570, 19), 675, 715, 19, accent);
                        if (skip || replay.done) {
                            playing = false;
                            play(whistleSound);
                            status = "Full time: "+to_string(match.gl) +" - "+to_string(match.gv);
                        }
                    }
                }
            }
        } catch (const exception& ex) {
            status = ex.what();
            playing = false;
            txt(cut(status, 1000), 250, 735, 18, ORANGE);
        }
        // Draw the modal on top and prevent clicks from reaching the underlying screen.
        if (exitRequest != 0) {
            DrawRectangle(0, 0, 1280, 800, {0, 0, 0, 175});
            tile(295, 268, 690, 250, panel);
            centered("Unsaved changes", 640, 291, 30, gold);
            centered(exitRequest == 2 ? "Are you sure you want to exit?" :
                     "Return to the main menu?", 640, 344, 23);
            centered("Your progress will be lost unless you save.", 640, 380, 19, muted);
            uiBlocked = !modalAtStart;
            int choice = 0;
            if (button("Save and leave", 320, 435, 205, 48, true)) choice = 1;
            if (button("Leave without saving", 535, 435, 230, 48)) choice = 2;
            if (button("Cancel", 775, 435, 185, 48)) choice = 3;
            if (modalAtStart && IsKeyPressed(KEY_ESCAPE)) choice = 3;
            if (choice == 1 || choice == 2) {
                try {
                    if (choice == 1) guardar(l, rng);
                    dirty = false;
                    playing = false;
                    if (exitRequest == 2) running = false;
                    else { active = false; status.clear(); }
                    exitRequest = 0;
                } catch (const exception& ex) {
                    status = ex.what();
                    exitRequest = 0; // Stay in the game if saving fails.
                }
            } else if (choice == 3) exitRequest = 0;
            uiBlocked = false;
        }
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexturePro(frame.texture,{0, 0, 1280, -800},{float(ox), float(oy), 1280*zoom, 800*zoom},{0, 0}, 0, WHITE);
        EndDrawing();
    }

    if (audio) {
        StopSound(crowdSound);
        UnloadSound(crowdSound);
        UnloadSound(clickSound);
        UnloadSound(goalSound);
        UnloadSound(whistleSound);
        CloseAudioDevice();
    }

    if (customFont)UnloadFont(uiFont);
    UnloadRenderTexture(frame);
    CloseWindow();
}
