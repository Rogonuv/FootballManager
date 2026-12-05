#pragma once
#include "raylib.h"
#include "Partido.h"
#include <algorithm>
#include <cmath>
#include <random>
#include <string>
#include <vector>
// Continuous tactical replay. Poisson remains authoritative for the score.
class Replay {
    enum class State { Restart, Carry, Flight, Collect, Celebration};
    enum class Kick { Center, Throw, Corner, GoalKick};
    enum class End { Pass, Steal, Goal, Save, Wide, Corner, Throw, Rebound};
    static constexpr float X = 280, Y = 155, W = 950, H = 530, CX = 755, CY = 420;
    State state = State::Restart;
    Kick kick = Kick::Center;
    End outcome = End::Pass;
    std::mt19937 random;
    int side = 0, owner = 9, receiver = 0, receiveSide = 0, lastTouch = 0;
    size_t nextGoal = 0;
    float elapsed = 0, duration = 105, timer = 0, actionTime = 1, flightTime = 1;
    Vector2 origin{}, destination{}, restartPoint{}, runTarget{}, velocity[2][11]{};
    std::vector<int> goals;
    std::vector<float> goalTimes;
    std::string description;
    int rnd(int lo, int hi) {
        return std::uniform_int_distribution<int>(lo, hi)(random);
    }

    float randf(float lo, float hi) {
        return std::uniform_real_distribution<float>(lo, hi)(random);
    }

    static float dir(int a) {
        return a == 0 ? 1.f:-1.f;
    }

    static Vector2 add(Vector2 a, Vector2 b) {
        return {a.x + b.x, a.y + b.y};
    }

    static Vector2 sub(Vector2 a, Vector2 b) {
        return {a.x - b.x, a.y - b.y};
    }

    static Vector2 mul(Vector2 a, float k) {
        return {a.x*k, a.y*k};
    }

    static Vector2 mix(Vector2 a, Vector2 b, float t) {
        return add(a, mul(sub(b, a), t));
    }

    static float dist(Vector2 a, Vector2 b) {
        return std::hypot(a.x - b.x, a.y - b.y);
    }

    static float depth(int a, Vector2 p) {
        return a == 0 ?(p.x - X) / W:1 -(p.x - X) / W;
    }

    static float xAt(int a, float d) {
        return X + W*(a == 0 ? d:1 - d);
    }

    static Vector2 inside(Vector2 p) {
        return {std::clamp(p.x, X + 12, X + W - 12), std::clamp(p.y, Y + 12, Y + H - 12)};
    }

    static Vector2 home(int a, int i) {
        static constexpr float xs[] ={.025f, .25f, .25f, .22f, .22f, .40f, .52f, .56f, .70f, .73f, .70f};
        static constexpr float ys[] ={.50f, .12f, .88f, .37f, .63f, .50f, .32f, .66f, .16f, .50f, .84f};
        return {xAt(a, xs[i]), Y + H*(a == 0 ? ys[i]:1 - ys[i])};
    }

    int nearest(int a, Vector2 p, int except = -1, bool keeper = false)const {
        int best = keeper ? 0:1;
        float d = 1e9f;
        for (int i = keeper ? 0:1; i<11;++i)if (i != except) {
            float v = dist(players[a][i], p);
            if (v<d) {
                d = v;
                best = i;
            }
        }
        return best;
    }

    float space(int a, Vector2 p)const {
        return dist(p, players[1 - a][nearest(1 - a, p, -1, true)]);
    }

    bool due()const {
        return nextGoal<goals.size() && elapsed >= goalTimes[nextGoal];
    }

    void carry(int a, int i, const std::string& label) {
        side = a;
        owner = i;
        state = State::Carry;
        timer = 0;
        actionTime = randf(.55f, 1.05f);
        description = label;
        Vector2 p = players[a][i];
        runTarget = i == 0 ? p:inside({xAt(a, std::min(.86f, depth(a, p) + randf(.015f, .055f))), p.y + randf(-30, 30)});
    }

    void restart(Kick type, int a, Vector2 p) {
        state = State::Restart;
        kick = type;
        side = a;
        timer = 0;
        restartPoint = p;
        ball = p;
        if (type == Kick::Center) {
            owner = 9;
            description = "Saque de centro";
        } else if (type == Kick::GoalKick) {
            owner = 0;
            description = "Saque de puerta";
        } else if (type == Kick::Corner) {
            owner = nearest(a, p);
            ++corners[a];
            description = "Corner";
        } else {
            owner = nearest(a, p);
            ++throws[a];
            description = "Saque de banda";
        }
    }

    void launch(End end, int a, int i, Vector2 point, float speed, const std::string& label) {
        state = State::Flight;
        timer = 0;
        origin = ball;
        destination = point;
        receiveSide = a;
        receiver = i;
        outcome = end;
        lastTouch = side;
        flightTime = std::clamp(dist(origin, destination) / speed, .24f, 2.6f);
        description = label;
    }

    void pass(int i, bool longBall = false, bool safe = false) {
        Vector2 p = inside(add(players[side][i],{dir(side)*(longBall ? 35.f:12.f), randf(-12, 12)}));
        Vector2 middle = mix(ball, p, .55f);
        int rival = nearest(1 - side, middle);
        if (!safe && rnd(0, 99)<24 && dist(players[1 - side][rival], middle)<95) {
            launch(End::Steal, 1 - side, rival, middle, 440, "Interceptacion");
            return;
        }
        if (!safe && rnd(0, 99)<7) {
            launch(End::Throw, 1 - side, 0,{p.x, p.y<CY ? Y - 5:Y + H + 5}, 410, "Balon fuera por banda");
            return;
        }
        launch(End::Pass, side, i, p, longBall ? 540.f:440.f, longBall ? "Balon largo":"Pase");
    }

    int choosePass(bool forward) {
        int best = owner == 5 ? 6:5;
        float value = -1e9f;
        for (int i = 0; i<11;++i)if (i != owner) {
            Vector2 p = players[side][i];
            float d = dist(p, ball);
            if (d<32)continue;
            float v = randf(-65, 65) + std::min(space(side, p), 150.f)*.7f-std::abs(d - 180)*.23f+(p.x - ball.x)*dir(side)*(forward ? .65f:.10f);
            if (i == 0)v -= 110;
            if (v>value) {
                value = v;
                best = i;
            }
        }
        return best;
    }

    void shoot(bool goal) {
        ++shots[side];
        float gx = xAt(side, 1);
        int other = 1 - side;
        if (goal) {
            float gy = CY +(players[other][0].y>CY ? -1.f:1.f)*randf(22, 29);
            launch(End::Goal, side, owner,{gx + dir(side)*8, gy}, 760, "Remate a porteria");
            return;
        }
        int r = rnd(0, 99);
        if (r<35)launch(End::Save, other, 0, inside({xAt(other, .035f), CY + randf(-26, 26)}), 720, "Disparo / parada");
        else if (r<62)launch(End::Wide, other, 0,{gx + dir(side)*6, CY +(rnd(0, 1) ? 1.f:-1.f)*randf(60, 180)}, 710, "Remate desviado");
        else if (r<82)launch(End::Corner, side, 0,{gx + dir(side)*6, CY +(rnd(0, 1) ? 1.f:-1.f)*randf(42, 80)}, 680, "Desvio a corner");
        else {
            Vector2 p = inside({xAt(side, .87f), CY + randf(-85, 85)});
            int a = rnd(0, 1);
            launch(End::Rebound, a, nearest(a, p), p, 580, "Rebote en el area");
        }
    }

    void decide() {
        if (due()) {
            if (side != goals[nextGoal]) {
                int a = 1 - side, i = nearest(a, ball);
                launch(End::Steal, a, i, mix(ball, players[a][i], .65f), 420, "Recuperacion y contraataque");
                return;
            }
            Vector2 p = players[side][owner];
            if (owner != 0 && depth(side, p) >= .69f && std::abs(p.y - CY)<165) {
                shoot(true);
                return;
            }
            if (owner >= 8) {
                runTarget = inside({xAt(side, .77f), CY + std::clamp(p.y - CY, -105.f, 105.f)});
                timer = 0;
                actionTime = dist(p, runTarget) / 145.f +.6f;
                description = "Conduccion hacia el area";
                return;
            }
            int i = rnd(0, 2) + 8;
            Vector2 target = inside({xAt(side, .75f), CY + randf(-120, 120)});
            launch(End::Pass, side, i, target, 480, "Pase filtrado al espacio");
            return;
        }
        float d = depth(side, ball);
        int r = rnd(0, 99);
        if (owner == 0) {
            pass(choosePass(true), rnd(0, 1) == 0, true);
            return;
        }
        if (elapsed>18 && throws[0] + throws[1] == 0) {
            launch(End::Throw, 1 - side, 0,{ball.x, ball.y<CY ? Y - 5:Y + H + 5}, 440, "Despeje a la banda");
            return;
        }
        if (d>.64f &&(r<30 ||(elapsed>34 && corners[0] + corners[1] == 0))) {
            if (elapsed>34 && corners[0] + corners[1] == 0) {
                ++shots[side];
                launch(End::Corner, side, 0,{xAt(side, 1) + dir(side)*6, CY + 50}, 680, "Remate desviado a corner");
            } else shoot(false);
            return;
        }
        if (r<16 && space(side, ball)<110) {
            int a = 1 - side, i = nearest(a, ball);
            launch(End::Steal, a, i, mix(ball, players[a][i], .55f), 300, "Robo de balon");
            return;
        }
        if (r<30) {
            runTarget = inside({xAt(side, std::min(.85f, d +.09f)), ball.y + randf(-80, 80)});
            timer = 0;
            actionTime = randf(.8f, 1.3f);
            description = "Conduccion y desmarques";
            return;
        }
        if (r<43) {
            pass(owner == 8 ? 10:8, true);
            if (outcome == End::Pass)description = "Cambio de banda";
            return;
        }
        if (r<53 && d>.60f && std::abs(ball.y - CY)>130 && owner != 9) {
            pass(9, true);
            if (outcome == End::Pass)description = "Centro al area";
            return;
        }
        pass(choosePass(r>58), r>87);
    }

    bool receiving()const {
        return outcome == End::Pass || outcome == End::Steal || outcome == End::Save || outcome == End::Rebound;
    }

    void finishFlight() {
        ball = destination;
        if (outcome == End::Goal) {
            if (lastTouch == 0)++left;
            else++right;
            ++nextGoal;
            state = State::Celebration;
            timer = 0;
            description = "GOOOL!";
            return;
        }
        if (outcome == End::Wide) {
            restart(Kick::GoalKick, 1 - lastTouch,{xAt(1 - lastTouch, .045f), CY});
            return;
        }
        if (outcome == End::Corner) {
            restart(Kick::Corner, lastTouch,{xAt(lastTouch, 1), destination.y<CY ? Y:Y + H});
            return;
        }
        if (outcome == End::Throw) {
            restart(Kick::Throw, 1 - lastTouch,{std::clamp(ball.x, X + 12, X + W - 12), ball.y<CY ? Y:Y + H});
            return;
        }
        state = State::Collect;
        timer = 0;
        side = receiveSide;
        owner = receiver;
    }

    void movePlayers(float dt) {
        int press = nearest(1 - side, ball), cover = nearest(1 - side, ball, press);
        float shift = std::clamp((depth(side, ball) -.5f)*180.f, -85.f, 100.f);
        for (int a = 0; a<2;++a)for (int i = 0; i<11;++i) {
            bool attack = a == side;
            Vector2 base = home(a, i), p = base;
            if (i == 0) {
                p.x = xAt(a, .019f+(attack ? .013f:0));
                p.y = CY + std::clamp((ball.y - CY)*.16f, -27.f, 27.f);
            } else {
                p.x += dir(side)*(attack ? 45.f + shift:25.f + shift*.9f);
                p.y = CY +(base.y - CY)*(attack ? 1.02f:.72f) +(ball.y - CY)*(attack ? .17f:.25f);
                float wave = std::sin(elapsed*1.7f + i*1.9f + a);
                p.x += dir(a)*wave*(attack ? 28.f:13.f);
                p.y += wave*(attack ? 24.f:12.f);
                if (!attack && i == press)p = add(ball,{dir(side)*24, 10});
                if (!attack && i == cover)p = add(ball,{dir(side)*65, players[a][i].y<CY ? -45.f:45.f});
                float low = i <= 4 ? .08f:i <= 7 ? .19f:.31f, high = i <= 4 ? .68f:i <= 7 ? .80f:.87f;
                p.x = xAt(a, std::clamp(depth(a, p), low, high));
            }
            bool priority = false;
            if (state == State::Restart) {
                if (kick == Kick::Center) {
                    p = base;
                    if (i != 0)p.x = xAt(a, std::min(.46f, depth(a, p)));
                }
                if (kick == Kick::Corner && i != 0) {
                    if (attack && i >= 6)p ={xAt(a, .80f+(i % 3)*.045f), CY +(i - 8)*35.f};
                    if (!attack && i <= 7)p ={xAt(a, .11f+(i % 3)*.035f), CY +(i - 4)*30.f};
                }
                if (a == side && i == owner) {
                    p = inside(restartPoint);
                    priority = true;
                }
            }
            if (state == State::Carry && a == side && i == owner) {
                p = runTarget;
                priority = true;
            }
            if ((state == State::Flight || state == State::Collect) && receiving() && a == receiveSide && i == receiver) {
                p = inside(destination);
                priority = true;
            }
            if (state == State::Celebration && a == lastTouch && i >= 8) {
                p = inside({xAt(a, .87f), CY +(i - 9)*38.f});
            }
            if (i != 0 && !priority)for (int j = 1; j<11;++j)if (j != i) {
                Vector2 diff = sub(players[a][i], players[a][j]);
                float d = dist(diff,{0, 0});
                if (d>.01f && d<31)p = add(p, mul(diff,(31 - d) / d*.65f));
            }
            p = inside(p);
            Vector2 delta = sub(p, players[a][i]);
            float d = dist(delta,{0, 0});
            float speed = std::min(d*4.f, i == 0 ? 115.f:210.f);
            if (priority && i != 0)speed = std::min(d*5.f, 245.f);
            Vector2 wanted = d>.01f ? mul(delta, speed / d):Vector2{0, 0};
            velocity[a][i] = mix(velocity[a][i], wanted, std::min(1.f, dt*7.f));
            players[a][i] = inside(add(players[a][i], mul(velocity[a][i], dt)));
        }
    }

public:
    Vector2 players[2][11]{}, ball{};
    int left = 0, right = 0, shots[2]{}, corners[2]{}, throws[2]{};
    bool done = false;
    void reset(const Partido& match, std::mt19937& rng) {
        random = rng;
        left = right = 0;
        done = false;
        elapsed = 0;
        nextGoal = 0;
        goals.clear();
        goalTimes.clear();
        for (int i = 0; i<match.gl;++i)goals.push_back(0);
        for (int i = 0; i<match.gv;++i)goals.push_back(1);
        std::shuffle(goals.begin(), goals.end(), random);
        duration = std::max(105.f, 14.f*float(goals.size() + 1));
        for (size_t i = 0; i<goals.size();++i)goalTimes.push_back(duration*(float(i) + randf(.40f, .68f)) /(float(goals.size()) +.8f));
        for (int a = 0; a<2;++a) {
            shots[a] = corners[a] = throws[a] = 0;
            for (int i = 0; i<11;++i) {
                players[a][i] = home(a, i);
                velocity[a][i] ={0, 0};
                if (i != 0)players[a][i].x = xAt(a, std::min(.46f, depth(a, players[a][i])));
            }
        }
        restart(Kick::Center, rnd(0, 1),{CX, CY});
    }

    // Read-only presentation API; no change to simulation decisions.
    int possessionSide() const {
        return state == State::Carry ? side : -1;
    }

    int possessionPlayer() const {
        return state == State::Carry ? owner : -1;
    }

    float minute()const {
        return done ? 90.f:std::min(89.9f, 90*elapsed / duration);
    }

    std::string label()const {
        return done ? "FINAL DEL PARTIDO":description;
    }

    void update(float dt) {
        if (done || dt <= 0)return;
        elapsed += dt;
        timer += dt;
        movePlayers(dt);
        if (state == State::Restart) {
            ball = restartPoint;
            if (dist(players[side][owner], inside(restartPoint))<19 && timer>.65f) {
                if (kick == Kick::Corner) {
                    int i = owner == 9 ? 8:9;
                    launch(End::Pass, side, i, inside({xAt(side, .85f), CY + randf(-70, 70)}), 480, "Centro desde el corner");
                } else {
                    int i = kick == Kick::Center ? 5:choosePass(kick == Kick::GoalKick);
                    pass(i, kick == Kick::GoalKick, true);
                }
            }
        } else if (state == State::Carry) {
            ball = inside(add(players[side][owner],{dir(side)*9, 0}));
            if (timer >= actionTime)decide();
        } else if (state == State::Flight) {
            ball = mix(origin, destination, std::clamp(timer / flightTime, 0.f, 1.f));
            if (timer >= flightTime)finishFlight();
        } else if (state == State::Collect) {
            if (dist(players[receiveSide][receiver], destination)<17)carry(receiveSide, receiver, outcome == End::Save ? "Parada del portero":outcome == End::Steal ? "Recuperacion":outcome == End::Rebound ? "Segunda jugada":"Posesion");
        } else if (state == State::Celebration && timer >= 1.3f)restart(Kick::Center, 1 - lastTouch,{CX, CY});
        if (elapsed >= duration && nextGoal == goals.size() && state != State::Celebration && state != State::Flight) {
            done = true;
            description = "FINAL DEL PARTIDO";
        }
    }

};
