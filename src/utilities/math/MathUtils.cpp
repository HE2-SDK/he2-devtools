#include "MathUtils.h"

Eigen::Quaternionf EulerToQuat(const Eigen::AlignedVector3f& vec) {
	return Eigen::AngleAxisf(vec[1], Eigen::AlignedVector3f::UnitY()) * Eigen::AngleAxisf(vec[0], Eigen::AlignedVector3f::UnitX()) * Eigen::AngleAxisf(vec[2], Eigen::AlignedVector3f::UnitZ());
}

Eigen::AlignedVector3f MatrixToEuler(const Eigen::Matrix3f& mat) {
	auto absoluteEuler = mat.eulerAngles(1, 0, 2);

	return { absoluteEuler[1], absoluteEuler[0], absoluteEuler[2] };
}

Eigen::Affine3f TransformToAffine3f(const csl::math::Transform& transform) {
	Eigen::Affine3f affine;
	affine.fromPositionOrientationScale(transform.position, transform.rotation, transform.scale);
	return affine;
}

csl::math::Transform Affine3fToTransform(const Eigen::Affine3f& affine) {
	Eigen::Matrix3f rotation;
	Eigen::Matrix3f scaling;

	affine.computeRotationScaling(&rotation, &scaling);

	return { affine.translation(), Eigen::Quaternionf{ rotation }, scaling.diagonal() };
}

Ray3f NDCPosToWorldRay(const Eigen::Vector2f& screenPos, const Eigen::Projective3f& inverseCameraMatrix)
{
	Eigen::AlignedVector3f nearPoint{ (inverseCameraMatrix * Eigen::Vector4f{ screenPos.x(), screenPos.y(), 0.0f, 1.0f }).hnormalized() };
	Eigen::AlignedVector3f farPoint{ (inverseCameraMatrix * Eigen::Vector4f{ screenPos.x(), screenPos.y(), 1.0f, 1.0f }).hnormalized() };

	return { nearPoint, farPoint };
}
//
//Ray3f ScreenPosToWorldRay(const ImVec2 screenPos, const Eigen::Projective3f& inverseCameraMatrix)
//{
//	return NDCPosToWorldRay(ImGuiCoordsToNDC(screenPos), inverseCameraMatrix);
//}

FrustumRays NDCRectToFrustumRays(const Eigen::Vector2f& screenRect1, const Eigen::Vector2f& screenRect2, const Eigen::Projective3f& inverseCameraMatrix)
{
	Eigen::Vector2f botLeft{ std::fminf(screenRect1.x(), screenRect2.x()), std::fminf(screenRect1.y(), screenRect2.y()) };
	Eigen::Vector2f topRight{ std::fmaxf(screenRect1.x(), screenRect2.x()), std::fmaxf(screenRect1.y(), screenRect2.y()) };

	Eigen::Vector2f botRight{ topRight.x(), botLeft.y() };
	Eigen::Vector2f topLeft{ botLeft.x(), topRight.y() };

	return {
		NDCPosToWorldRay(topLeft, inverseCameraMatrix),
		NDCPosToWorldRay(topRight, inverseCameraMatrix),
		NDCPosToWorldRay(botRight, inverseCameraMatrix),
		NDCPosToWorldRay(botLeft, inverseCameraMatrix),
	};
}

//FrustumRays ScreenRectToFrustumRays(const ImVec2& screenRect1, const ImVec2& screenRect2, const Eigen::Projective3f& inverseCameraMatrix)
//{
//	return NDCRectToFrustumRays(ImGuiCoordsToNDC(screenRect1), ImGuiCoordsToNDC(screenRect2), inverseCameraMatrix);
//}

Frustum NDCRectToFrustum(const Eigen::Vector2f& screenRect1, const Eigen::Vector2f& screenRect2, const Eigen::Projective3f& inverseCameraMatrix)
{
	return NDCRectToFrustumRays(screenRect1, screenRect2, inverseCameraMatrix);
}

//Frustum ScreenRectToFrustum(const ImVec2& screenRect1, const ImVec2& screenRect2, const Eigen::Projective3f& inverseCameraMatrix)
//{
//	return NDCRectToFrustum(ImGuiCoordsToNDC(screenRect1), ImGuiCoordsToNDC(screenRect2), inverseCameraMatrix);
//}

ImVec2 ImGuiAbsoluteCoordsToImGuiClient(const ImVec2& coords)
{
	auto pos = ImGui::GetWindowContentRegionMin() + ImGui::GetWindowPos();

	return coords - pos;
}

ImVec2 ImGuiClientCoordsToImGuiAbsolute(const ImVec2& coords)
{
	auto pos = ImGui::GetWindowContentRegionMin() + ImGui::GetWindowPos();

	return coords + pos;
}

Eigen::Vector2f ImGuiClientCoordsToNDC(const ImVec2& coords)
{
	auto size = ImGui::GetWindowContentRegionMax() - ImGui::GetWindowContentRegionMin();

	return { 2 * coords.x / size.x - 1, 1 - 2 * coords.y / size.y };
}

ImVec2 NDCCoordsToImGuiClient(const Eigen::Vector2f& coords)
{
	auto size = ImGui::GetWindowContentRegionMax() - ImGui::GetWindowContentRegionMin();

	return { (coords.x() + 1.0f) * 0.5f * size.x, (1.0f - coords.y()) * 0.5f * size.y };
}

Eigen::Vector2f ImGuiAbsoluteCoordsToNDC(const ImVec2& coords)
{
	return ImGuiClientCoordsToNDC(ImGuiAbsoluteCoordsToImGuiClient(coords));
}

ImVec2 NDCCoordsToImGuiAbsolute(const Eigen::Vector2f& coords)
{
	return ImGuiClientCoordsToImGuiAbsolute(NDCCoordsToImGuiClient(coords));
}
