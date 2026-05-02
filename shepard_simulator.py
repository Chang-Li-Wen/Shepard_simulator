import sys
import os
import pygame
import sys
import os
import pygame
import math
import numpy as np
from stable_baselines3 import PPO
import argparse

# --- PyInstaller Path Helper ---
def resource_path(relative_path):
    """ Get absolute path to resource, works for dev and for PyInstaller """
    try:
        # PyInstaller creates a temp folder and stores path in _MEIPASS
        base_path = sys._MEIPASS
    except Exception:
        base_path = os.path.abspath(".")
    return os.path.join(base_path, relative_path)

# Look in 'build' during development, and the root during EXE runtime
sys.path.append(os.path.join(os.getcwd(), 'build'))
sys.path.append(resource_path('.'))

try:
    import pasture_engine
except ImportError as e:
    print(f"Error: Could not find pasture_engine: {e}")
    sys.exit(1)

def get_movement_deltas(action_type="human", ai_action=None, pasture=None):
    """
    Unified API for movement. 
    - Human: Uses mouse position relative to the dog.
    - AI: Uses 9 discrete grid actions.
    """
    dx, dy = 0, 0

    if action_type == "human" and pasture is not None:
        # 1. Get current mouse position
        mx, my = pygame.mouse.get_pos()

        # if mx == 0 and my == 0:
        #     return 0, 0
        
        # 2. Get current dog position from C++
        dog = pasture.get_dog()
        
        # 3. Calculate vector from dog to mouse
        dx = mx - dog.x
        dy = my - dog.y
        
        # Deadzone: If mouse is very close to dog, don't move (prevents jitter)
        if abs(dx) < 5 and abs(dy) < 5:
            return 0, 0
            
    elif action_type == "ai" and ai_action is not None:
        # Mapping for the RL agent (same as before)
        mapping = {
            0: (0, -1), 1: (1, -1), 2: (1, 0), 3: (1, 1),
            4: (0, 1),  5: (-1, 1), 6: (-1, 0), 7: (-1, -1),
            8: (0, 0)
        }
        dx, dy = mapping.get(ai_action, (0, 0))

    # Normalize: This is CRITICAL. 
    # It ensures the dog moves at a constant speed regardless of 
    # how far the mouse is or if the AI moves diagonally.
    mag = (dx**2 + dy**2)**0.5
    if mag > 0:
        dx /= mag
        dy /= mag
        
    return dx, dy

# --- Configuration ---
WIDTH, HEIGHT = 832, 640
SHEEP_COUNT = 300
FPS = 60  # Changed from 10 to 60 for smoothness

# Colors
GREEN = (34, 139, 34)
WHITE = (255, 255, 255)
RED   = (200, 0, 0)
YELLOW = (255, 255, 0)

SEPARATION_W = 0.3
ALIGNMENT_W = 0.1
COHESION_W = 0.004

OBSERVABLE_DIST = 22
NEIGHBOR_DIST = 10

SCARE_RADIUS = 60.0
SCARE_FACTOR = 4.0

FRICTION = 0.96 # 0.96
SOCIAL_THRESHOLD = 0.00 # Start small and increase if they still jitter
FENCES = [
    pasture_engine.Fence(590, 0, 610, 500)
    # pasture_engine.Fence(700, 550, 710, 560),
    # pasture_engine.Fence(700, 50, 710, 60)
]

MODEL_PATH = "shepard_vector_v1.zip"
USE_AI = None

def get_ai_action(model, pasture):
    """
    Matches the Vector observation space (6,) of the new training environment.
    """
    if model is not None:
        # 1. Fetch the raw vector [SheepAvgX, SheepAvgY, DogX, DogY, GateX, GateY]
        # Make sure the C++ method is correctly named 'get_vector_observation'
        raw_obs = pasture.get_vector_observation()
        
        # 2. Normalize to [0, 1] exactly like in your training loop
        # This is CRITICAL. If you don't divide by WIDTH/HEIGHT, 
        # the model will see values it doesn't recognize (e.g. 800 instead of 0.8).
        normalized_obs = np.array([
            raw_obs[0] / WIDTH,  raw_obs[1] / HEIGHT, # Sheep Center
            raw_obs[2] / WIDTH,  raw_obs[3] / HEIGHT, # Dog Pos
            raw_obs[4] / WIDTH,  raw_obs[5] / HEIGHT  # Gate Pos
        ], dtype=np.float32)

        # 3. Predict
        # model.predict expects the observation. 
        # For MlpPolicy, this is just the flat array.
        action, _ = model.predict(normalized_obs, deterministic=True)
        
        return action.item() 
    
    # Default to action 8 (Stay Still) if no model
    return 8

def main():
    pygame.init()
    screen = pygame.display.set_mode((WIDTH, HEIGHT))
    pygame.display.set_caption("AI Shepherd Simulator")
    clock = pygame.time.Clock()
    font = pygame.font.SysFont("Arial", 18)

    parser = argparse.ArgumentParser(description="Shepherd Simulator")
    parser.add_argument("--mode", type=str, default="human", choices=["human", "ai"],
                        help="Choose 'human' or 'ai' control")
    parser.add_argument("--config", type=str, default="config.yaml",
                        help="Path to the constants YAML file")
    args = parser.parse_args()

    USE_AI = (args.mode == "ai")

    # --- MODEL LOADING ---
    model = None
    if USE_AI:
        if os.path.exists(MODEL_PATH):
            print(f"Loading trained model: {MODEL_PATH}")
            model = PPO.load(MODEL_PATH)
        else:
            print("Model file not found! Running with RANDOM POLICY.")

    # --- ENGINE INIT ---
    pasture = pasture_engine.Pasture(
        SHEEP_COUNT, WIDTH, HEIGHT, 
        SEPARATION_W, ALIGNMENT_W, COHESION_W, 
        OBSERVABLE_DIST, NEIGHBOR_DIST,
        SCARE_RADIUS, SCARE_FACTOR,
        FRICTION, SOCIAL_THRESHOLD, FENCES
    )

    running = True
    while running:
        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                running = False

        # --- MOVEMENT LOGIC ---
        if USE_AI:
            ai_action = get_ai_action(model, pasture)
            dx, dy = get_movement_deltas("ai", ai_action, pasture)
        else:
            dx, dy = get_movement_deltas("human", None, pasture)

        # Update C++ Physics
        pasture.update(dx, dy)

        # --- DRAWING ---
        screen.fill(GREEN)
        
        # 1. Draw Fences
        for f in FENCES:
            pygame.draw.rect(screen, (101, 67, 33), (f.x1, f.y1, f.x2-f.x1, f.y2-f.y1))

        # 2. Draw Sheep
        for s in pasture.get_sheep():
            pygame.draw.circle(screen, WHITE, (int(s.x), int(s.y)), 5)

        # 3. Draw Dog
        dog = pasture.get_dog() 
        pygame.draw.circle(screen, RED, (int(dog.x), int(dog.y)), 8)

        # 4. Draw AI Grid Overlay (Debug)
        # obs_grid = pasture.get_vector_observation()
        # cell_w, cell_h = WIDTH / 64, HEIGHT / 64
        # for row in range(64):
        #     for col in range(64):
        #         if obs_grid[row * 64 + col] > 0:
        #             s = pygame.Surface((cell_w, cell_h))
        #             s.set_alpha(100)
        #             # Dog shows as 1.0 (Reddish), Sheep as 0.5 (Blueish)
        #             color = (0, 0, 255) if obs_grid[row*64+col] < 0.8 else (255, 255, 0)
        #             s.fill(color) 
        #             screen.blit(s, (col * cell_w, row * cell_h))

        # --- UI ---
        mode_str = "AI CONTROL" if USE_AI else "HUMAN CONTROL"
        mode_text = font.render(f"Mode: {mode_str}", True, YELLOW)
        score_text = font.render(f"Score: {int(pasture.get_score())}", True, WHITE)
        screen.blit(mode_text, (10, 10))
        screen.blit(score_text, (10, 35))

        pygame.display.flip()
        clock.tick(FPS)

    pygame.quit()

if __name__ == "__main__":
    main()