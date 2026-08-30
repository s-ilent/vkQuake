/*
===========================================================================
vr_ui.c - 3D Virtual UI screen, laser pointer raycasting & HUD placement
===========================================================================
*/

#include "vr.h"

void VR_GetVirtualUIScreenMatrix(float *matrix)
{
	memset(matrix, 0, 16 * sizeof(float));
	matrix[0] = 1.0f;
	matrix[5] = 1.0f;
	matrix[10] = 1.0f;
	matrix[15] = 1.0f;
	matrix[14] = -2.0f; // Floating 2 meters in front of view in VIEW space
}

qboolean VR_RaycastVirtualUI(const vec3_t ray_start, const vec3_t ray_dir, float *ui_x, float *ui_y)
{
	// Plane equation for 2D UI quad at z = -2.0m in VIEW space
	if (fabsf(ray_dir[2]) < 1e-4f)
		return false;

	float t = (-2.0f - ray_start[2]) / ray_dir[2];
	if (t < 0)
		return false;

	float hit_x = ray_start[0] + t * ray_dir[0];
	float hit_y = ray_start[1] + t * ray_dir[1];

	// Quad aspect ratio assumed 16:9, width 2.0m, height 1.125m
	if (hit_x < -1.0f || hit_x > 1.0f || hit_y < -0.5625f || hit_y > 0.5625f)
		return false;

	*ui_x = (hit_x + 1.0f) / 2.0f; // Normalized 0..1
	*ui_y = (0.5625f - hit_y) / 1.125f;

	return true;
}
