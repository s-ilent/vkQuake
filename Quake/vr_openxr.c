/*
===========================================================================
vr_openxr.c - OpenXR lifecycle, session, and swapchain management for vkQuake
===========================================================================
*/

#include "vr.h"

vr_state_t vr_state;

cvar_t vr_enabled = {"vr_enabled", "1", true};
cvar_t vr_world_scale = {"vr_world_scale", "1.0", true};
cvar_t vr_floor_offset = {"vr_floor_offset", "0", true};
cvar_t vr_snap_turn = {"vr_snap_turn", "45", true};
cvar_t vr_turn_speed = {"vr_turn_speed", "1.0", true};
cvar_t vr_aimmode = {"vr_aimmode", "7", true};
cvar_t vr_lefthanded = {"vr_lefthanded", "0", true};
cvar_t vr_gunangle = {"vr_gunangle", "32", true};
cvar_t vr_gunmodelscale = {"vr_gunmodelscale", "1.0", true};
cvar_t vr_gunmodely = {"vr_gunmodely", "0", true};
cvar_t vr_movement_mode = {"vr_movement_mode", "0", true};
cvar_t vr_viewkick = {"vr_viewkick", "0", true};
cvar_t vr_crosshair = {"vr_crosshair", "2", true};

static PFN_xrGetVulkanGraphicsRequirements2KHR pfnGetVulkanGraphicsRequirements2KHR = NULL;
static PFN_xrCreateVulkanInstanceKHR pfnCreateVulkanInstanceKHR = NULL;
static PFN_xrGetVulkanGraphicsDevice2KHR pfnGetVulkanGraphicsDevice2KHR = NULL;
static PFN_xrCreateVulkanDeviceKHR pfnCreateVulkanDeviceKHR = NULL;

qboolean VR_InitOpenXRInstance(void)
{
	XrResult res;

	Cvar_RegisterVariable(&vr_enabled);
	Cvar_RegisterVariable(&vr_world_scale);
	Cvar_RegisterVariable(&vr_floor_offset);
	Cvar_RegisterVariable(&vr_snap_turn);
	Cvar_RegisterVariable(&vr_turn_speed);
	Cvar_RegisterVariable(&vr_aimmode);
	Cvar_RegisterVariable(&vr_lefthanded);
	Cvar_RegisterVariable(&vr_gunangle);
	Cvar_RegisterVariable(&vr_gunmodelscale);
	Cvar_RegisterVariable(&vr_gunmodely);
	Cvar_RegisterVariable(&vr_movement_mode);
	Cvar_RegisterVariable(&vr_viewkick);
	Cvar_RegisterVariable(&vr_crosshair);

	if (COM_CheckParm("-novr") || !vr_enabled.value)
	{
		Con_Printf("VR disabled via command line or cvar.\n");
		return false;
	}

	memset(&vr_state, 0, sizeof(vr_state));

	const char *enabled_extensions[] = {
		XR_KHR_VULKAN_ENABLE2_EXTENSION_NAME
	};

	XrInstanceCreateInfo create_info = {
		.type = XR_TYPE_INSTANCE_CREATE_INFO,
		.applicationInfo = {
			.applicationName = "vkQuake VR",
			.applicationVersion = 1,
			.engineName = "vkQuake",
			.engineVersion = 1,
			.apiVersion = XR_CURRENT_API_VERSION
		},
		.enabledExtensionCount = 1,
		.enabledExtensionNames = enabled_extensions
	};

	res = xrCreateInstance(&create_info, &vr_state.instance);
	if (XR_FAILED(res))
	{
		Con_Printf("Failed to create OpenXR instance: %d\n", res);
		return false;
	}

	XrSystemGetInfo system_info = {
		.type = XR_TYPE_SYSTEM_GET_INFO,
		.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY
	};

	res = xrGetSystem(vr_state.instance, &system_info, &vr_state.system_id);
	if (XR_FAILED(res))
	{
		Con_Printf("Failed to get OpenXR system HMD: %d\n", res);
		xrDestroyInstance(vr_state.instance);
		vr_state.instance = XR_NULL_HANDLE;
		return false;
	}

	xrGetInstanceProcAddr(vr_state.instance, "xrGetVulkanGraphicsRequirements2KHR", (PFN_xrVoidFunction*)&pfnGetVulkanGraphicsRequirements2KHR);
	xrGetInstanceProcAddr(vr_state.instance, "xrCreateVulkanInstanceKHR", (PFN_xrVoidFunction*)&pfnCreateVulkanInstanceKHR);
	xrGetInstanceProcAddr(vr_state.instance, "xrGetVulkanGraphicsDevice2KHR", (PFN_xrVoidFunction*)&pfnGetVulkanGraphicsDevice2KHR);
	xrGetInstanceProcAddr(vr_state.instance, "xrCreateVulkanDeviceKHR", (PFN_xrVoidFunction*)&pfnCreateVulkanDeviceKHR);

	if (!pfnGetVulkanGraphicsRequirements2KHR || !pfnCreateVulkanInstanceKHR || !pfnGetVulkanGraphicsDevice2KHR || !pfnCreateVulkanDeviceKHR)
	{
		Con_Printf("OpenXR Vulkan Enable2 extension functions missing.\n");
		xrDestroyInstance(vr_state.instance);
		vr_state.instance = XR_NULL_HANDLE;
		return false;
	}

	XrGraphicsRequirementsVulkan2KHR reqs = { .type = XR_TYPE_GRAPHICS_REQUIREMENTS_VULKAN2_KHR };
	res = pfnGetVulkanGraphicsRequirements2KHR(vr_state.instance, vr_state.system_id, &reqs);
	if (XR_FAILED(res))
	{
		Con_Printf("Failed to get Vulkan graphics requirements from OpenXR: %d\n", res);
		xrDestroyInstance(vr_state.instance);
		vr_state.instance = XR_NULL_HANDLE;
		return false;
	}

	vr_state.initialized = true;
	vr_state.active = true;
	Con_Printf("OpenXR instance initialized successfully for vkQuake.\n");
	return true;
}

qboolean VR_GetVulkanRequirements(VkInstance *out_instance, VkPhysicalDevice *out_phys_dev, VkDevice *out_device)
{
	(void)out_instance; (void)out_phys_dev; (void)out_device;
	return vr_state.initialized;
}

static qboolean CreateSwapchain(vr_swapchain_t *sc, int64_t format, uint32_t width, uint32_t height, XrSwapchainUsageFlags usage)
{
	XrSwapchainCreateInfo create_info = {
		.type = XR_TYPE_SWAPCHAIN_CREATE_INFO,
		.usageFlags = usage,
		.format = format,
		.sampleCount = 1,
		.width = width,
		.height = height,
		.faceCount = 1,
		.arraySize = 1,
		.mipCount = 1
	};

	XrResult res = xrCreateSwapchain(vr_state.session, &create_info, &sc->handle);
	if (XR_FAILED(res))
		return false;

	sc->width = width;
	sc->height = height;

	uint32_t count = 0;
	xrEnumerateSwapchainImages(sc->handle, 0, &count, NULL);
	sc->image_count = count;
	sc->images = (XrSwapchainImageVulkanKHR *)calloc(count, sizeof(XrSwapchainImageVulkanKHR));
	for (uint32_t i = 0; i < count; i++)
		sc->images[i].type = XR_TYPE_SWAPCHAIN_IMAGE_VULKAN_KHR;

	xrEnumerateSwapchainImages(sc->handle, count, &count, (XrSwapchainImageBaseHeader *)sc->images);
	return true;
}

qboolean VR_InitSessionAndSwapchains(VkInstance instance, VkPhysicalDevice phys_dev, VkDevice device, uint32_t queue_family_index)
{
	if (!vr_state.initialized)
		return false;

	XrGraphicsBindingVulkanKHR binding = {
		.type = XR_TYPE_GRAPHICS_BINDING_VULKAN_KHR,
		.instance = instance,
		.physicalDevice = phys_dev,
		.device = device,
		.queueFamilyIndex = queue_family_index,
		.queueIndex = 0
	};

	XrSessionCreateInfo session_info = {
		.type = XR_TYPE_SESSION_CREATE_INFO,
		.next = &binding,
		.systemId = vr_state.system_id
	};

	XrResult res = xrCreateSession(vr_state.instance, &session_info, &vr_state.session);
	if (XR_FAILED(res))
	{
		Con_Printf("Failed to create OpenXR session: %d\n", res);
		return false;
	}

	// Create Reference Spaces (Stage / Local / View)
	XrReferenceSpaceCreateInfo space_info = {
		.type = XR_TYPE_REFERENCE_SPACE_CREATE_INFO,
		.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_STAGE,
		.poseInReferenceSpace = { .orientation = {0,0,0,1}, .position = {0,0,0} }
	};
	res = xrCreateReferenceSpace(vr_state.session, &space_info, &vr_state.stage_space);
	if (XR_FAILED(res))
	{
		space_info.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
		xrCreateReferenceSpace(vr_state.session, &space_info, &vr_state.stage_space);
	}

	space_info.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW;
	xrCreateReferenceSpace(vr_state.session, &space_info, &vr_state.view_space);

	// Query recommended view configuration
	vr_state.view_config_props.type = XR_TYPE_VIEW_CONFIGURATION_PROPERTIES;
	xrGetViewConfigurationProperties(vr_state.instance, vr_state.system_id, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, &vr_state.view_config_props);

	uint32_t view_count = 0;
	xrEnumerateViewConfigurationViews(vr_state.instance, vr_state.system_id, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 0, &view_count, NULL);
	vr_state.view_count = view_count;
	for (uint32_t i = 0; i < view_count && i < 2; i++)
		vr_state.view_config_views[i].type = XR_TYPE_VIEW_CONFIGURATION_VIEW;
	xrEnumerateViewConfigurationViews(vr_state.instance, vr_state.system_id, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, view_count, &view_count, vr_state.view_config_views);

	// Create swapchains for eye 0 and eye 1
	for (uint32_t i = 0; i < 2; i++)
	{
		uint32_t w = vr_state.view_config_views[i].recommendedImageRectWidth;
		uint32_t h = vr_state.view_config_views[i].recommendedImageRectHeight;
		CreateSwapchain(&vr_state.eyes[i].color_swapchain, VK_FORMAT_R8G8B8A8_SRGB, w, h, XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT | XR_SWAPCHAIN_USAGE_TRANSFER_SRC_BIT);
		CreateSwapchain(&vr_state.eyes[i].depth_swapchain, VK_FORMAT_D32_SFLOAT, w, h, XR_SWAPCHAIN_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
	}

	VR_InitActions();

	Con_Printf("OpenXR session and swapchains created (%dx%d per eye).\n",
		vr_state.view_config_views[0].recommendedImageRectWidth,
		vr_state.view_config_views[0].recommendedImageRectHeight);

	return true;
}

void VR_Shutdown(void)
{
	if (!vr_state.initialized)
		return;

	for (int i = 0; i < 2; i++)
	{
		if (vr_state.eyes[i].color_swapchain.handle)
		{
			xrDestroySwapchain(vr_state.eyes[i].color_swapchain.handle);
			free(vr_state.eyes[i].color_swapchain.images);
		}
		if (vr_state.eyes[i].depth_swapchain.handle)
		{
			xrDestroySwapchain(vr_state.eyes[i].depth_swapchain.handle);
			free(vr_state.eyes[i].depth_swapchain.images);
		}
	}

	if (vr_state.stage_space) xrDestroySpace(vr_state.stage_space);
	if (vr_state.view_space) xrDestroySpace(vr_state.view_space);
	if (vr_state.session) xrDestroySession(vr_state.session);
	if (vr_state.instance) xrDestroyInstance(vr_state.instance);

	memset(&vr_state, 0, sizeof(vr_state));
	Con_Printf("OpenXR subsystem shut down.\n");
}

void VR_PushYaw(void)
{
	vr_state.readbackYaw = true;
}

static void VR_PollEvents(void)
{
	if (!vr_state.instance)
		return;

	XrEventDataBuffer event = { .type = XR_TYPE_EVENT_DATA_BUFFER };
	while (xrPollEvent(vr_state.instance, &event) == XR_SUCCESS)
	{
		switch (event.type)
		{
		case XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED: {
			XrEventDataSessionStateChanged *state_event = (XrEventDataSessionStateChanged *)&event;
			vr_state.session_state = state_event->state;
			if (state_event->state == XR_SESSION_STATE_READY)
			{
				XrSessionBeginInfo begin_info = {
					.type = XR_TYPE_SESSION_BEGIN_INFO,
					.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO
				};
				xrBeginSession(vr_state.session, &begin_info);
				vr_state.session_running = true;
			}
			else if (state_event->state == XR_SESSION_STATE_STOPPING)
			{
				xrEndSession(vr_state.session);
				vr_state.session_running = false;
			}
			break;
		}
		default:
			break;
		}
		event.type = XR_TYPE_EVENT_DATA_BUFFER;
	}
}

void VR_BeginFrame(void)
{
	VR_PollEvents();

	if (!vr_state.session_running)
		return;

	vr_state.frame_state.type = XR_TYPE_FRAME_STATE;
	xrWaitFrame(vr_state.session, NULL, &vr_state.frame_state);

	XrFrameBeginInfo begin_info = { .type = XR_TYPE_FRAME_BEGIN_INFO };
	xrBeginFrame(vr_state.session, &begin_info);
}

void VR_EndFrame(void)
{
	if (!vr_state.session_running)
		return;

	XrFrameEndInfo end_info = {
		.type = XR_TYPE_FRAME_END_INFO,
		.displayTime = vr_state.frame_state.predictedDisplayTime,
		.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE,
		.layerCount = 0,
		.layers = NULL
	};

	xrEndFrame(vr_state.session, &end_info);
}
