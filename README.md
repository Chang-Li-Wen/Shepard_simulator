# Shepherd Simulator

Hi! This is a **Shepherd Simulator** where you can control a shepherd to herd sheep into a fence. I have also prepared an API for you to train your own AI models to control the shepherd. 

The game's engine is developed in **C++** for high-performance physics and uses **Pygame** for visualization and the Python interface.

## How to Run

Follow these steps to build the engine and launch the simulator:

1. **Create the build directory:**
   ```bash
   mkdir build
   cd build
   ```
2. **Configure with CMake:**
   ```bash
   cmake ..
   ```
4. **Compile the Engine**
   ```bash
   ninja
   # OR
   make
   ```
5. **Run the simulator:**
   ```bash
   cd ..
   python shepard_simulator.py
   ```

## Features
* **C++ Physics Engine:** Efficient handling of boid-based flocking behavior and shepherd-sheep interactions.
* **AI Training Ready:** Includes a clean API to hook up Reinforcement Learning frameworks (like Stable Baselines3).
* **Pygame Visualization:** Real-time visual feedback of the shepherd's performance and sheep movement.
