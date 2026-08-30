/*
===========================================================================
vr.h - OpenXR Virtual Reality subsystem for vkQuake
===========================================================================
*/

#ifndef VR_H
#define VR_H

#include "quakedef.h"

#define XR_USE_PLATFORM_XLIB 1
#define XR_USE_GRAPHICS_API_VULKAN 1
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

#define meters_to_units (vr_world_scale.value / (1.5f * 0.0254f))

typedef struct {
	XrSwapchain handle;
	uint32_t image_count;
	XrSwapchainImageVulkanKHR *images;
	VkImageView *views;
	uint32_t width;
	uint32_t height;
} vr_swapchain_t;

typedef struct {
	XrView view;
	vr_swapchain_t color_swapchain;
	vr_swapchain_t depth_swapchain;
	float fov_x, fov_y;
} vr_eye_t;

typedef struct {
	vec3_t position;      // in Quake world units
	vec3_t orientation;   // Euler angles: pitch, yaw, roll
	XrPosef raw_pose;
	qboolean active;
} vr_controller_t;

typedef struct {
	qboolean initialized;
	qboolean active;
	qboolean session_running;
	XrInstance instance;
	XrSystemId system_id;
	XrSession session;
	XrSessionState session_state;
	XrSpace stage_space;
	XrSpace view_space;
	XrSpace hand_spaces[2];

	XrFrameState frame_state;
	XrViewConfigurationProperties view_config_props;
	XrViewConfigurationView view_config_views[2];
	XrView views[2];
	uint32_t view_count;

	vr_eye_t eyes[2];
	vr_swapchain_t ui_swapchain;

	vr_controller_t controllers[2]; // 0: offhand, 1: dominant

	float vrYaw;
	qboolean readbackYaw;

	vec3_t headOrigin;
	vec3_t lastHeadOrigin;
	vec3_t vr_room_scale_move;
	vec3_t vr_viewOffset;

	uint32_t current_color_image_index[2];
	uint32_t current_depth_image_index[2];

	// Action set & actions
	XrActionSet action_set;
	XrAction pose_action;
	XrAction trigger_action;
	XrAction trigger_value_action;
	XrAction grip_action;
	XrAction thumbstick_action;
	XrAction thumbstick_click_action;
	XrAction button_a_action;
	XrAction button_b_action;
	XrAction button_x_action;
	XrAction button_y_action;
	XrAction haptic_action;
	XrPath hand_paths[2];
} vr_state_t;

extern vr_state_t vr_state;

// Cvars
extern cvar_t vr_enabled;
extern cvar_t vr_world_scale;
extern cvar_t vr_floor_offset;
extern cvar_t vr_snap_turn;
extern cvar_t vr_turn_speed;
extern cvar_t vr_aimmode;
extern cvar_t vr_lefthanded;
extern cvar_t vr_gunangle;
extern cvar_t vr_gunmodelscale;
extern cvar_t vr_gunmodely;
extern cvar_t vr_movement_mode;
extern cvar_t vr_viewkick;
extern cvar_t vr_crosshair;

// Core VR functions
void VR_InitActions(void);
qboolean VR_InitOpenXRInstance(void);
qboolean VR_GetVulkanRequirements(VkInstance *out_instance, VkPhysicalDevice *out_phys_dev, VkDevice *out_device);
qboolean VR_InitSessionAndSwapchains(VkInstance instance, VkPhysicalDevice phys_dev, VkDevice device, uint32_t queue_family_index);
void VR_Shutdown(void);
void VR_PushYaw(void);
void VR_UpdatePosesAndInput(void);
void VR_BeginFrame(void);
void VR_EndFrame(void);

#endif // VR_H
