/*
===========================================================================
vr_input.c - OpenXR action sets, motion controller tracking & aiming
===========================================================================
*/

#include "vr.h"
#include "client.h"
#include "input.h"

static void headQuatToEuler(XrQuaternionf q, float vrYaw, vec3_t out)
{
	float sqw = q.w * q.w;
	float sqx = q.x * q.x;
	float sqy = q.y * q.y;
	float sqz = q.z * q.z;

	out[ROLL] = -atan2f(2.0f * (q.x * q.y + q.w * q.z), sqw - sqx + sqy - sqz) * (180.0f / M_PI);
	out[PITCH] = -asinf(CLAMP(-1.0f, -2.0f * (q.y * q.z - q.w * q.x), 1.0f)) * (180.0f / M_PI);
	out[YAW] = atan2f(2.0f * (q.x * q.z + q.w * q.y), sqw - sqx - sqy + sqz) * (180.0f / M_PI) + vrYaw;
}

void VR_InitActions(void)
{
	if (!vr_state.initialized || !vr_state.session)
		return;

	XrActionSetCreateInfo set_info = {
		.type = XR_TYPE_ACTION_SET_CREATE_INFO,
		.actionSetName = "gameplay",
		.localizedActionSetName = "Gameplay",
		.priority = 0
	};
	xrCreateActionSet(vr_state.instance, &set_info, &vr_state.action_set);

	XrActionCreateInfo action_info = {
		.type = XR_TYPE_ACTION_CREATE_INFO,
		.actionType = XR_ACTION_TYPE_POSE_INPUT,
		.actionName = "hand_pose",
		.localizedActionName = "Hand Pose",
		.countSubactionPaths = 2,
		.subactionPaths = vr_state.hand_paths
	};

	xrStringToPath(vr_state.instance, "/user/hand/left", &vr_state.hand_paths[0]);
	xrStringToPath(vr_state.instance, "/user/hand/right", &vr_state.hand_paths[1]);

	xrCreateAction(vr_state.action_set, &action_info, &vr_state.pose_action);

	// Create hand spaces
	for (int i = 0; i < 2; i++)
	{
		XrActionSpaceCreateInfo space_info = {
			.type = XR_TYPE_ACTION_SPACE_CREATE_INFO,
			.action = vr_state.pose_action,
			.subactionPath = vr_state.hand_paths[i],
			.poseInActionSpace = { .orientation = {0,0,0,1}, .position = {0,0,0} }
		};
		xrCreateActionSpace(vr_state.session, &space_info, &vr_state.hand_spaces[i]);
	}

	XrSessionActionSetsAttachInfo attach_info = {
		.type = XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO,
		.countActionSets = 1,
		.actionSets = &vr_state.action_set
	};
	xrAttachSessionActionSets(vr_state.session, &attach_info);
}

void VR_UpdatePosesAndInput(void)
{
	if (!vr_state.session_running || !vr_state.session)
		return;

	// Sync OpenXR actions
	XrActiveActionSet active_set = {
		.actionSet = vr_state.action_set,
		.subactionPath = XR_NULL_PATH
	};
	XrActionsSyncInfo sync_info = {
		.type = XR_TYPE_ACTIONS_SYNC_INFO,
		.countActiveActionSets = 1,
		.activeActionSets = &active_set
	};
	xrSyncActions(vr_state.session, &sync_info);

	// Locate Views / Head Pose
	XrViewLocateInfo view_locate_info = {
		.type = XR_TYPE_VIEW_LOCATE_INFO,
		.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
		.displayTime = vr_state.frame_state.predictedDisplayTime,
		.space = vr_state.stage_space
	};

	XrViewState view_state = { .type = XR_TYPE_VIEW_STATE };
	uint32_t view_count = 0;
	xrLocateViews(vr_state.session, &view_locate_info, &view_state, 2, &view_count, vr_state.views);

	if (view_count >= 2)
	{
		XrPosef head_pose = vr_state.views[0].pose;
		vr_state.headOrigin[0] = -head_pose.position.z * meters_to_units;
		vr_state.headOrigin[1] = -head_pose.position.x * meters_to_units;
		vr_state.headOrigin[2] =  head_pose.position.y * meters_to_units;
	}

	// Locate Controllers
	int dom_idx = (vr_lefthanded.value != 0) ? 0 : 1;
	int off_idx = 1 - dom_idx;

	int hand_map[2] = { off_idx, dom_idx };

	for (int i = 0; i < 2; i++)
	{
		XrSpaceLocation location = { .type = XR_TYPE_SPACE_LOCATION };
		xrLocateSpace(vr_state.hand_spaces[i], vr_state.stage_space, vr_state.frame_state.predictedDisplayTime, &location);

		vr_controller_t *ctrl = &vr_state.controllers[hand_map[i]];
		if ((location.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT) &&
			(location.locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))
		{
			ctrl->active = true;
			ctrl->raw_pose = location.pose;
			ctrl->position[0] = -location.pose.position.z * meters_to_units;
			ctrl->position[1] = -location.pose.position.x * meters_to_units;
			ctrl->position[2] =  location.pose.position.y * meters_to_units;

			vec3_t euler;
			headQuatToEuler(location.pose.orientation, vr_state.vrYaw, euler);
			ctrl->orientation[PITCH] = euler[PITCH];
			ctrl->orientation[YAW]   = euler[YAW];
			ctrl->orientation[ROLL]  = euler[ROLL];
		}
		else
		{
			ctrl->active = false;
		}
	}
}
