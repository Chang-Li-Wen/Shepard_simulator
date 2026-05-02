#ifndef PASTURE_H
#define PASTURE_H

#include <vector>

struct Sheep {
    float x, y;

    // Social Channel
    float svx, svy;
    float sax, say;

    // Panic Channel
    float pvx, pvy;
    float pax, pay;

    float vx, vy;
};

struct Fence {
    float x1, y1, x2, y2;
};

struct Shepard {
    float x, y;
    float speed;

    // Just the signature here
    void update_position(float dx, float dy, float width, float height, const std::vector<Fence>& fences);
};



class Pasture {
public:
    // Updated Constructor to take weights
    Pasture(int sheep_count, float width, float height, 
            float sep_w, float ali_w, float coh_w,
            float obs_dist, float nei_dist,
            float sc_rad, float sc_fact,
            float fric, float soc_thresh, const std::vector<Fence>& fences);

    void update(float dog_dx, float dog_dy);
    float get_score() const { return current_score; }
    const Shepard& get_dog() const;
    const std::vector<Sheep>& get_sheep() const;
    std::vector<float> get_vector_observation() const;

private:
    int num_sheep;
    float width, height;
    
    // Boid Weights
    float separation_weight;
    float alignment_weight;
    float cohesion_weight;

    float observable_dist;
    float neighbor_dist;
    // New: Shepherd parameters
    float scare_radius;
    float scare_factor;
    float friction; // New member

    float social_threshold; // New member
    float current_score = 0.0f;

    Shepard dog;
    std::vector<Fence> fences;
    

    std::vector<Sheep> flock;

    void calc_sheep_force();
    void calc_shepard_force(float dog_x, float dog_y);
    void apply_physics();
    void update_score();
};

#endif