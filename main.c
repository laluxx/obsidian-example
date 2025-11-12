#include <obsidian/camera.h>
#include <obsidian/common.h>
#include <obsidian/context.h>
#include <obsidian/font.h>
#include <obsidian/input.h>
#include <obsidian/obsidian.h>
#include <obsidian/renderer.h>
#include <obsidian/vertico.h>
#include <obsidian/vulkan_setup.h>
#include <obsidian/window.h>
#include <stdio.h>
#include <sys/types.h>

int sw = 1920;
int sh = 1080;

Font *jetbrains;



void key_callback(int key, int action, int mods) {
    if (vertico.is_active) {
        if (action == GLFW_PRESS || action == GLFW_REPEAT) {
            // Handle backspace
            if (key == GLFW_KEY_BACKSPACE) {
                vertico_backspace();
                return;
            }
            
            // Handle all printable characters (self-insert)
            vertico_handle_char_input(key, mods);
            // Note: vertico_handle_char_input will handle the character if it's printable,
            // otherwise it does nothing and falls through to keychord processing
        }
    }
    
    // Process keychords (will use vertico keymap if active, global keymap otherwise)
    if (!keychord_process_key(&keymap, key, action, mods)) {
        // Key not handled by keychord system
        // Your other input handling here
    }
}

void scroll_callback(double xoffset, double yoffset) {
    if (!camera.active) {
        float zoomSpeed = 0.5f;
        
        vec3 forward;
        glm_vec3_copy(camera.front, forward);
        glm_vec3_scale(forward, yoffset * zoomSpeed, forward);
        glm_vec3_add(camera.position, forward, camera.position);
    }
}

double lastX = WIDTH / 2.0f, lastY = HEIGHT / 2.0f;
bool firstMouse = true;

bool middleMousePressed = false;
bool rightMousePressed = false;
bool shiftMiddleMousePressed = false;
double lastPanX = 0.0, lastPanY = 0.0;
double lastOrbitX = 0.0, lastOrbitY = 0.0; 
vec3 orbitPivot = {0.0f, 0.0f, 0.0f};  // The point we're orbiting around
float orbitDistance = 10.0f;           // Distance from pivot


void cursor_pos_callback(double xpos, double ypos) {
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
        return;  // Skip first frame to avoid jump
    }

    double xoffset = xpos - lastX;
    double yoffset = lastY - ypos;

    if (camera.active) {
        // Normal FPS camera control - always update lastX/lastY
        lastX = xpos;
        lastY = ypos;
        camera_process_mouse(&camera, xoffset, yoffset);
    }
    else if (rightMousePressed) {
        // Right mouse: freelook in editor mode - always update lastX/lastY
        lastX = xpos;
        lastY = ypos;
        camera_process_mouse(&camera, xoffset, yoffset);
    }
    else if (middleMousePressed) {
        if (shiftMiddleMousePressed) {
            if (camera.use_look_at) {
                camera_disable_orbit_mode(&camera);
                printf("Panning - orbit mode disabled\n");
            }
            // SHIFT + MIDDLE MOUSE: PAN
  
            float panSpeed = 0.005f;

            vec3 right, up;
            glm_vec3_cross(camera.front, camera.up, right);
            glm_vec3_normalize(right);
            glm_vec3_copy(camera.up, up);
            glm_vec3_normalize(up);

            vec3 panMovement = {0.0f, 0.0f, 0.0f};

            vec3 rightMove;
            glm_vec3_scale(right, (float)-xoffset * panSpeed, rightMove);
            glm_vec3_add(panMovement, rightMove, panMovement);

            vec3 upMove;
            glm_vec3_scale(up, (float)-yoffset * panSpeed, upMove);
            glm_vec3_add(panMovement, upMove, panMovement);

            glm_vec3_add(camera.position, panMovement, camera.position);

        } else {
            // MIDDLE MOUSE ONLY: ORBIT
            float orbitSpeed = 0.01f;
            camera_orbit_around_point(&camera, orbitPivot,
                                      (float)(xoffset * orbitSpeed),
                                      (float)(yoffset * orbitSpeed));
        }

        lastX = xpos;
        lastY = ypos;
    }
    else {
        // Not doing anything - just update last position to avoid jumps
        lastX = xpos;
        lastY = ypos;
    }
}

void mouse_button_callback(int button, int action, int mods) {
    // Only handle mouse buttons in editor mode (camera inactive)
    if (!camera.active) {
        // Middle mouse button - orbit/pan
        if (button == MOUSE_BUTTON_MIDDLE) {
            if (action == PRESS) {
                middleMousePressed = true;
                getCursorPos(context.window, &lastPanX, &lastPanY);
                getCursorPos(context.window, &lastOrbitX, &lastOrbitY);
                
                shiftMiddleMousePressed = (mods & MOD_SHIFT);
                
                // 1If not panning, calculate the pivot point for orbiting
                if (!shiftMiddleMousePressed) {
                    vec3 hitPoint;
                    bool hitGround = raycast_to_ground(&camera, hitPoint);
                    glm_vec3_copy(hitPoint, orbitPivot);
                    
                    // Calculate distance from camera to pivot
                    vec3 toPivot;
                    glm_vec3_sub(orbitPivot, camera.position, toPivot);
                    orbitDistance = glm_vec3_norm(toPivot);
                    
                    printf("Orbit pivot set to: (%.2f, %.2f, %.2f)\n", orbitPivot[0], orbitPivot[1], orbitPivot[2]);
                    printf("Orbit distance: %.2f\n", orbitDistance);
                }
                
            } else if (action == RELEASE) {
                middleMousePressed = false;
                shiftMiddleMousePressed = false;
                
                camera.use_look_at = false;
                printf("Orbit mode disabled - returning to normal camera control\n");
            }
        }
        
        // Right mouse button - freelook with WASD
        if (button == MOUSE_BUTTON_RIGHT) {
            if (action == PRESS) {
                rightMousePressed = true;
                // Get initial position BEFORE disabling cursor
                getCursorPos(context.window, &lastX, &lastY);
                setInputMode(context.window, CURSOR, CURSOR_DISABLED);
            } else if (action == RELEASE) {
                rightMousePressed = false;
                setInputMode(context.window, CURSOR, CURSOR_NORMAL);
            }
        }
    }
}




void function() {
    printf("KeyChord works!\n");
}



int main() {
    initWindow(sw, sh, "Vemax");

    registerKeyCallback(key_callback);
    registerScrollCallback(scroll_callback);
    registerMouseButtonCallback(mouse_button_callback);
    registerCursorPosCallback(cursor_pos_callback);


    keychord_bind(&keymap, "M-n f p", function,                 "Test function bind",       PRESS);
    keychord_bind(&keymap, "t",       toggle_ambient_occlusion, "Toggle ambient occlusion", PRESS);
    keychord_bind(&keymap, "f",       look_at_world_origin,     "Look at world origin",     PRESS);
    keychord_bind(&keymap, "ESC",     toggle_editor_mode,       "Toggle editor mode",       PRESS);
    keychord_bind(&keymap, "C-h m",   print_scene_meshes,       "Print scene meshes",       PRESS);
    keychord_bind(&keymap, "<up>",    camera_snap_up,           "Snap camera up",           RELEASE);
    keychord_bind(&keymap, "<down>",  camera_snap_down,         "Snap camera down",         PRESS | REPEAT);
    keychord_bind(&keymap, "<left>",  camera_snap_left,         "Snap camera left",         PRESS);
    keychord_bind(&keymap, "<right>", camera_snap_right,        "Snap camera right",        PRESS);
    keychord_bind(&keymap, "C-h k",   vertico_show_keybindings, "Show keybindings",         PRESS);
    keychord_bind(&keymap, "C-h z",   vertico_show_keybindings, "Show keybindings",         PRESS);
    keychord_bind(&keymap, "C-h r",   vertico_show_keybindings, "Show keybindings",         PRESS);
    keychord_bind(&keymap, "C-h o",   vertico_show_keybindings, "Show keybindings",         PRESS);
    keychord_bind(&keymap, "M-=",     nextTheme,                "Next theme",               PRESS);
    keychord_bind(&keymap, "M--",     previousTheme,            "Previous theme",           PRESS);


    keymap_print_bindings(&keymap);

    jetbrains = load_font("./assets/fonts/JetBrainsMono-Regular.ttf", 81);
    load_gltf("./assets/gltf/AnimatedCube/glTF/AnimatedCube.gltf", &scene); // PASS

    vertico_init();


    loadThemeByName("doom-one");


    printf("RED is: %f\n",   CT.cursor.r);
    printf("GREEN is: %f\n", CT.cursor.g);
    printf("BLUE is: %f\n",  CT.cursor.b);
    printf("ALPHA is: %f\n", CT.cursor.a);




    while (!windowShouldClose()) {
        beginFrame();

        if (vertico.is_active) {
            vertico_render();
        }
        
        
        text3D(jetbrains, "Hello 3D!",   (vec3){0.0f, 5.0f, 10.0f}, 6, CT.text);
        text3D(jetbrains, "Press SPACE", (vec3){0.0f, 4.5f, 10.0f}, 6, CT.variable);
        
        // Render axes 
        float lineLength = 10000.0f;
        Color xColor = hexToColor("#EF4F6B"); // #EF4F6B X #FF6490 #FF6490
        Color yColor = {0.529f, 0.839f, 0.008f, 1.0f}; // #87D602 Y #95FF03
        Color zColor = {0.161f, 0.549f, 0.961f, 1.0f}; // #298CF5 Z #2DB1FF
        line((vec3){-lineLength, 0.0f, 0.0f}, (vec3){lineLength, 0.0f, 0.0f}, xColor);
        line((vec3){0.0f, -lineLength, 0.0f}, (vec3){0.0f, lineLength, 0.0f}, yColor);
        line((vec3){0.0f, 0.0f, -lineLength}, (vec3){0.0f, 0.0f, lineLength}, zColor);
        
        
        sphere((vec3){0, 0, 30}, 5, 80, 80, YELLOW);
        
        endFrame();      
    }
    
    vkDeviceWaitIdle(context.device);

    destroy_font(jetbrains);
    cleanup(&context);    

    return 0;
}
