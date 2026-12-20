#pragma once
#include "Ray.h"
#include "Frustum.h"

Eigen::Quaternionf EulerToQuat(const Eigen::AlignedVector3f& vec);
Eigen::AlignedVector3f MatrixToEuler(const Eigen::Matrix3f& mat);
Eigen::Affine3f TransformToAffine3f(const csl::math::Transform& transform);
csl::math::Transform Affine3fToTransform(const Eigen::Affine3f& transform);
Ray3f NDCPosToWorldRay(const Eigen::Vector2f& screenPos, const Eigen::Projective3f& inverseCameraMatrix);
//Ray3f ScreenPosToWorldRay(const ImVec2 screenPos, const Eigen::Projective3f& inverseCameraMatrix);
FrustumRays NDCRectToFrustumRays(const Eigen::Vector2f& screenRect1, const Eigen::Vector2f& screenRect2, const Eigen::Projective3f& inverseCameraMatrix);
//FrustumRays ScreenRectToFrustumRays(const ImVec2& screenRect1, const ImVec2& screenRect2, const Eigen::Projective3f& inverseCameraMatrix);
Frustum NDCRectToFrustum(const Eigen::Vector2f& screenRect1, const Eigen::Vector2f& screenRect2, const Eigen::Projective3f& inverseCameraMatrix);
//Frustum ScreenRectToFrustum(const ImVec2& screenRect1, const ImVec2& screenRect2, const Eigen::Projective3f& inverseCameraMatrix);

ImVec2 ImGuiAbsoluteCoordsToImGuiClient(const ImVec2& coords);
ImVec2 ImGuiClientCoordsToImGuiAbsolute(const ImVec2& coords);
Eigen::Vector2f ImGuiClientCoordsToNDC(const ImVec2& coords);
ImVec2 NDCCoordsToImGuiClient(const Eigen::Vector2f& coords);
Eigen::Vector2f ImGuiAbsoluteCoordsToNDC(const ImVec2& coords);
ImVec2 NDCCoordsToImGuiAbsolute(const Eigen::Vector2f& coords);
