#include "pasture.h"
#include <random>
#include <cmath>
#include <algorithm> // for std::clamp

Pasture::Pasture(int sheep_count, float w, float h, 
                 float sep_w, float ali_w, float coh_w, 
                 float obs_dist, float nei_dist,
                 float sc_rad, float sc_fact,
                 float fric, float soc_thresh,
                 const std::vector<Fence>& fence_list) 
    : num_sheep(sheep_count), width(w), height(h), 
      separation_weight(sep_w), alignment_weight(ali_w), cohesion_weight(coh_w),
      observable_dist(obs_dist), neighbor_dist(nei_dist),
      scare_radius(sc_rad), scare_factor(sc_fact),
      friction(fric), social_threshold(soc_thresh),
      fences(fence_list) 
{
    std::random_device rd;
    std::default_random_engine gen(rd()); 

    std::uniform_real_distribution<float> dist_x(0, 590);
    std::uniform_real_distribution<float> dist_y(0, height);
    std::uniform_real_distribution<float> dist_v(-0.4f, 0.4f);

    // Initialize Sheep
    for (int i = 0; i < num_sheep; ++i) {
        flock.push_back({dist_x(gen), dist_y(gen), dist_v(gen), dist_v(gen), 0, 0});
    }

    // Initialize Shepard in the middle of the field
    dog.x = width / 2.0f;
    dog.y = height / 2.0f;
    dog.speed = 5.0f; // You can adjust this "scaler" as needed
}

// Updated to take move deltas (WASD input)
void Pasture::update(float move_dx, float move_dy) {
    // 1. Update the Shepard's position first
    dog.update_position(move_dx, move_dy, width, height, fences);

    // 2. Calculate forces based on the dog's NEW position
    calc_sheep_force(); 
    calc_shepard_force(dog.x, dog.y); 
    apply_physics();

    update_score();
}

// Add this so Python can get the dog's coordinates for drawing
const Shepard& Pasture::get_dog() const {
    return dog;
}

const std::vector<Sheep>& Pasture::get_sheep() const {
    return flock;
}


void Pasture::update_score() {
    float total = 0.0f;
    const float vp1_x = 700.0f; float vp1_y = 550.0f;
    const float vp2_x = 700.0f; float vp2_y = 50.0f;
    const float sigma = 200.0f; 
    const float weight = 10.0f;

    float too_far_weight = 0.005;

    auto dog = this->get_dog(); 
    
    // Initialize with a very large number so any sheep distance will be smaller
    float min_dist_sq = 1e10f; 

    for (const auto& s : flock) {
        // 1. Calculate squared distance to this sheep for the penalty
        float ddx = s.x - dog.x;
        float ddy = s.y - dog.y;
        float d_dist_sq = (ddx * ddx) + (ddy * ddy);
        
        if (d_dist_sq < min_dist_sq) {
            min_dist_sq = d_dist_sq;
        }

        // 2. Standard Waypoint Logic (Sheep distance to goal)
        float target_x, target_y;
        if (s.x < 600.0f) {
            target_x = vp1_x; target_y = vp1_y;
        } else {
            target_x = vp2_x; target_y = vp2_y;
        }

        float dx = s.x - target_x;
        float dy = s.y - target_y;
        float dist = std::sqrt(dx * dx + dy * dy);

        float sheep_reward = std::exp(-dist / sigma) * weight;

        if (s.x >= 600.0f) {
            sheep_reward += 2.0f * weight; 
        }

        total += sheep_reward;
    }

    // 3. Apply Continuous Penalty: -0.005 * min(dist to sheep)
    float min_dist = std::sqrt(min_dist_sq);
    total += 60/min_dist; // reward for being close to sheep and scare dist is 60 so the highest scroe is 0.5

    current_score = total;
}



// in pasture.cpp
std::vector<float> Pasture::get_vector_observation() const {
    // We will return 6 values: 
    // [AvgSheepX, AvgSheepY, DogX, DogY, GateX, GateY]
    std::vector<float> obs;
    obs.reserve(6);

    float total_x = 0.0f;
    float total_y = 0.0f;

    // 1. Calculate Average Center of Sheep
    for (const auto& s : flock) {
        total_x += s.x;
        total_y += s.y;
    }
    obs.push_back(total_x / (float)flock.size());
    obs.push_back(total_y / (float)flock.size());
    

    // 2. Get Dog Position
    auto dog = this->get_dog();
    obs.push_back(dog.x);
    obs.push_back(dog.y);

    // 3. Get Gate Center (Hardcoded as requested)
    obs.push_back(600.0f);
    obs.push_back(550.0f);

    return obs;
}

void Shepard::update_position(float dx, float dy, float width, float height, const std::vector<Fence>& fences) {
    x += dx * speed;
    y += dy * speed;

    // 1. Field Boundary Checks
    if (x < 0) x = 0;
    if (x > width) x = width;
    if (y < 0) y = 0;
    if (y > height) y = height;

    // 2. Fence Collision (Solid Wall Logic)
    for (const auto& f : fences) {
        if (x > f.x1 && x < f.x2 && y > f.y1 && y < f.y2) {
            float dL = x - f.x1;
            float dR = f.x2 - x;
            float dT = y - f.y1;
            float dB = f.y2 - y;

            float minDist = dL;
            int side = 0; // 0:Left, 1:Right, 2:Top, 3:Bottom

            if (dR < minDist) { minDist = dR; side = 1; }
            if (dT < minDist) { minDist = dT; side = 2; }
            if (dB < minDist) { minDist = dB; side = 3; }

            // Snap dog to the outside of the fence
            if (side == 0) x = f.x1;
            else if (side == 1) x = f.x2;
            else if (side == 2) y = f.y1;
            else if (side == 3) y = f.y2;
        }
    }
}

void Pasture::calc_sheep_force() {
    for (auto& s1 : flock) {
        s1.sax = 0; s1.say = 0; 
        
        float avg_vx = 0, avg_vy = 0, avg_px = 0, avg_py = 0, sep_x = 0, sep_y = 0;
        int neighbors = 0;

        for (auto& s2 : flock) {
            if (&s1 == &s2) continue;
            float dx = s1.x - s2.x;
            float dy = s1.y - s2.y;
            float d_sq = dx * dx + dy * dy;

            if (d_sq < observable_dist * observable_dist) {
                float d = std::sqrt(d_sq);
                if (d > 0.001f) { // NaN safety
                    if (d < neighbor_dist) {
                        sep_x += (s1.x - s2.x) / d;
                        sep_y += (s1.y - s2.y) / d;
                    }
                    avg_vx += s2.svx;
                    avg_vy += s2.svy;
                    avg_px += s2.x;
                    avg_py += s2.y;
                    neighbors++;
                }
            }
        }

        if (neighbors > 0) {
            avg_vx /= neighbors; avg_vy /= neighbors;
            avg_px /= neighbors; avg_py /= neighbors;

            s1.sax += (avg_vx - s1.svx) * alignment_weight;
            s1.say += (avg_vy - s1.svy) * alignment_weight;
            s1.sax += (avg_px - s1.x) * cohesion_weight;
            s1.say += (avg_py - s1.y) * cohesion_weight;
            s1.sax += sep_x * separation_weight;
            s1.say += sep_y * separation_weight;
        }

        float sax_sq = s1.sax * s1.sax;
        float say_sq = s1.say * s1.say;
        if (sax_sq + say_sq < social_threshold * social_threshold) {
            s1.sax = 0.0f; s1.say = 0.0f;
        }
    }
}

void Pasture::calc_shepard_force(float dog_x, float dog_y) {
    for (auto& s : flock) {
        s.pax = 0; s.pay = 0;

        float dx = s.x - dog_x;
        float dy = s.y - dog_y;
        float dist_sq = dx * dx + dy * dy;

        // Use the scare_radius from the Shepard's perspective
        if (dist_sq < scare_radius * scare_radius && dist_sq > 0.001f) {
            float d = std::sqrt(dist_sq);
            float push = scare_factor / d;

            s.pax += (dx / d) * push;
            s.pay += (dy / d) * push;
        }
    }
}

void Pasture::apply_physics() {
    float max_social_speed = 2.0f;
    float max_panic_speed = 8.0f;

    for (auto& s : flock) {
        s.svx += s.sax; s.svy += s.say;
        s.pvx += s.pax; s.pvy += s.pay;

        s.pvx *= friction; s.pvy *= friction;

        // Panic to Social transfer
        float boost_x = s.pvx * 0.02f;
        float boost_y = s.pvy * 0.02f;
        s.svx += boost_x; s.svy += boost_y;
        s.pvx -= boost_x; s.pvy -= boost_y;

        // Speed Limits
        float s_speed = std::sqrt(s.svx * s.svx + s.svy * s.svy);
        if (s_speed > max_social_speed && s_speed > 0.01f) {
            s.svx = (s.svx / s_speed) * max_social_speed;
            s.svy = (s.svy / s_speed) * max_social_speed;
        }

        float p_speed = std::sqrt(s.pvx * s.pvx + s.pvy * s.pvy);
        if (p_speed > max_panic_speed && p_speed > 0.01f) {
            s.pvx = (s.pvx / p_speed) * max_panic_speed;
            s.pvy = (s.pvy / p_speed) * max_panic_speed;
        }

        s.x += (s.svx + s.pvx);
        s.y += (s.svy + s.pvy);
        s.vx = s.svx + s.pvx;
        s.vy = s.svy + s.pvy;

        // Boundary thickness for smoother bounces
        float bt = 5.0f;
        if (s.x < bt) { s.x = bt; s.svx *= -1; s.pvx *= -1; }
        if (s.x > width - bt) { s.x = width - bt; s.svx *= -1; s.pvx *= -1; }
        if (s.y < bt) { s.y = bt; s.svy *= -1; s.pvy *= -1; }
        if (s.y > height - bt) { s.y = height - bt; s.svy *= -1; s.pvy *= -1; }

        // Fence Collision
        for (const auto& f : fences) {
            if (s.x > f.x1 && s.x < f.x2 && s.y > f.y1 && s.y < f.y2) {
                float dL = s.x - f.x1;
                float dR = f.x2 - s.x;
                float dT = s.y - f.y1;
                float dB = f.y2 - s.y;

                float minDist = dL;
                int side = 0;
                if (dR < minDist) { minDist = dR; side = 1; }
                if (dT < minDist) { minDist = dT; side = 2; }
                if (dB < minDist) { minDist = dB; side = 3; }

                if (side == 0) { s.x = f.x1; s.svx *= -1; s.pvx *= -1; }
                else if (side == 1) { s.x = f.x2; s.svx *= -1; s.pvx *= -1; }
                else if (side == 2) { s.y = f.y1; s.svy *= -1; s.pvy *= -1; }
                else if (side == 3) { s.y = f.y2; s.svy *= -1; s.pvy *= -1; }
            }
        }
    }
}