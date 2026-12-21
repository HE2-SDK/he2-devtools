#pragma once
#include <utilities/math/Ray.h>
#include <utilities/math/Frustum.h>
#include <utilities/math/MathUtils.h>
#include <ui/operation-modes/OperationMode.h>
#include <ui/operation-modes/behaviors/ForwardDeclarations.h>
#include "SurfRideElement.h"
#include "Context.h"

template<> struct MousePicking3DRecursiveRaycastBehaviorTraits<ui::operation_modes::modes::surfride_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::surfride_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	using ObjectType = ui::operation_modes::modes::surfride_editor::SurfRideElement;
	using LocationType = Ray3f;
	const char* GetObjectName(ui::operation_modes::modes::surfride_editor::SurfRideElement object) {
		switch (object.type) {
		case ui::operation_modes::modes::surfride_editor::SurfRideElement::Type::SCENE: return ResolveScenePath(*context.project, object.path)->name;
		case ui::operation_modes::modes::surfride_editor::SurfRideElement::Type::CAMERA: return ResolveCameraPath(*context.project, object.path)->name;
		case ui::operation_modes::modes::surfride_editor::SurfRideElement::Type::LAYER: return ResolveLayerPath(*context.project, object.path)->name;
		case ui::operation_modes::modes::surfride_editor::SurfRideElement::Type::CAST: return ResolveCastPath(*context.project, object.path)->name;
		default: return nullptr;
		}
	}
	bool IsSelectable(ui::operation_modes::modes::surfride_editor::SurfRideElement object) { return object.type != ui::operation_modes::modes::surfride_editor::SurfRideElement::Type::CAST || !object.runtimePath.has_value() ? false : context.ResolveRuntimeCast(object)->transform->display; }
	bool Intersects(ui::operation_modes::modes::surfride_editor::SurfRideElement object, const Ray3f& ray) { return Intersects(*context.ResolveRuntimeCast(object), ray); }
	void GetRootObjects(csl::ut::MoveArray<ui::operation_modes::modes::surfride_editor::SurfRideElement>& rootObjects) {
		auto* runtimeScene = context.FindRuntimeScene(context.focusedScene->id);

		for (auto* layer : runtimeScene->GetLayers())
			if (!(layer->flags & 0x100))
				for (auto* rootCast : layer->GetCasts())
					rootObjects.push_back(*rootCast);
	}

	void GetChildren(ui::operation_modes::modes::surfride_editor::SurfRideElement object, csl::ut::MoveArray<ui::operation_modes::modes::surfride_editor::SurfRideElement>& children) {
		auto* cast = context.ResolveRuntimeCast(object);

		for (auto* child : cast->GetChildren())
			children.push_back(*child);

		//if (cast->castData->GetType() == ucsl::resources::swif::swif_version::SRS_CASTNODE::Type::REFERENCE && static_cast<SurfRide::ReferenceCast*>(cast)->refLayer)
		//	for (auto* child : static_cast<SurfRide::ReferenceCast*>(cast)->refLayer->GetCasts())
		//		children.push_back(*child->castData);
	}

	void GetFrustumResults(const Frustum& frustum, csl::ut::MoveArray<ui::operation_modes::modes::surfride_editor::SurfRideElement>& results) {
		for (auto* layer : context.FindRuntimeScene(context.focusedScene->id)->GetLayers())
			GetFrustumResultsForLayer(layer, frustum, results);
	}

	void GetFrustumResultsForLayer(SurfRide::Layer* layer, const Frustum& frustum, csl::ut::MoveArray<ui::operation_modes::modes::surfride_editor::SurfRideElement>& results) {
		if (!(layer->flags & 0x100))
			for (auto* cast : layer->GetCasts())
				GetFrustumResultsForCast(cast, frustum, results);
	}

	void GetFrustumResultsForCast(SurfRide::Cast* cast, const Frustum& frustum, csl::ut::MoveArray<ui::operation_modes::modes::surfride_editor::SurfRideElement>& results) {
		if (cast->transform->display && frustum.Test(cast->transform->transformationMatrix * context.GetPivotTranslation(cast) * Eigen::AlignedVector3f::Zero()))
			results.push_back(*cast);

		//if (cast->castData->GetType() == ucsl::resources::swif::swif_version::SRS_CASTNODE::Type::REFERENCE && static_cast<SurfRide::ReferenceCast*>(cast)->refLayer)
		//	GetFrustumResultsForLayer(static_cast<SurfRide::ReferenceCast*>(cast)->refLayer, frustum, results);

		for (auto* child : cast->GetChildren())
			GetFrustumResultsForCast(child, frustum, results);
	}

	bool Intersects(const SurfRide::Cast& cast, const Ray3f& ray) {
		switch (static_cast<ucsl::resources::swif::swif_version::SRS_CASTNODE::Type>(cast.flags & 0xF)) {
		case ucsl::resources::swif::swif_version::SRS_CASTNODE::Type::IMAGE: return Intersects(*cast.transform, context.GetPivotTranslation(&cast), static_cast<const SurfRide::ImageCast&>(cast).size, ray);
		case ucsl::resources::swif::swif_version::SRS_CASTNODE::Type::SLICE: return Intersects(*cast.transform, context.GetPivotTranslation(&cast), static_cast<const SurfRide::SliceCast&>(cast).size, ray);
		default: return false;
		}
	}

#ifdef DEVTOOLS_TARGET_SDK_wars
	bool Intersects(const SurfRide::Transform3D& transform, const Eigen::Translation3f& pivotTranslation, const ucsl::resources::swif::swif_version::Vector2& size, const Ray3f& ray) {
#else
	bool Intersects(const SurfRide::Transform & transform, const Eigen::Translation3f & pivotTranslation, const ucsl::resources::swif::swif_version::Vector2 & size, const Ray3f & ray) {
#endif
		auto halfSize = size / 2.0f;

		Eigen::Affine3f invertedTransformMatrix{ pivotTranslation.inverse() * transform.transformationMatrix.inverse() };
		Eigen::ParametrizedLine<float, 3> worldLine{ ray };
		Eigen::ParametrizedLine<float, 3> localLine{ invertedTransformMatrix * ray };
		Eigen::Hyperplane<float, 3> castPlane{ { 0.0f, 0.0f, 1.0f },{ 0.0f, 0.0f, 0.0f } };

		auto intersectionPoint = localLine.intersectionPoint(castPlane);
		auto botLeft = -halfSize;
		auto topRight = halfSize;

		return botLeft.x() <= intersectionPoint.x() && botLeft.y() <= intersectionPoint.y() && topRight.x() >= intersectionPoint.x() && topRight.y() >= intersectionPoint.y();
	}
};

#include <ui/operation-modes/behaviors/prefabs/MousePicking3DRecursiveRaycast.h>

template<> struct MousePicking3DBehaviorTraits<ui::operation_modes::modes::surfride_editor::Context> : MousePicking3DRecursiveRaycastMousePicking3DBehaviorTraitsImpl<ui::operation_modes::modes::surfride_editor::Context> {
	using MousePicking3DRecursiveRaycastMousePicking3DBehaviorTraitsImpl::MousePicking3DRecursiveRaycastMousePicking3DBehaviorTraitsImpl;
};

template<> struct MousePicking3DCameraProvider<ui::operation_modes::modes::surfride_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::surfride_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	bool GetCameraMatrix(Eigen::Projective3f& inverseCameraMatrix) {
		if (!context.focusedScene)
			return false;

		inverseCameraMatrix = context.GetFocusedSceneCameraMatrix().inverse();
		return true;
	}
};

#include <ui/operation-modes/behaviors/prefabs/MousePicking3D.h>

template<> struct MousePickingBehaviorTraits<ui::operation_modes::modes::surfride_editor::Context> : MousePicking3DMousePickingBehaviorTraitsImpl<ui::operation_modes::modes::surfride_editor::Context> {
	using MousePicking3DMousePickingBehaviorTraitsImpl::MousePicking3DMousePickingBehaviorTraitsImpl;
};

template<> struct SelectionBehaviorTraits<ui::operation_modes::modes::surfride_editor::Context> {
	using ObjectType = ui::operation_modes::modes::surfride_editor::SurfRideElement;
};

template<> struct SelectionAabbBehaviorTraits<ui::operation_modes::modes::surfride_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::surfride_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	bool CalculateAabb(const csl::ut::MoveArray<ui::operation_modes::modes::surfride_editor::SurfRideElement>& elements, csl::geom::Aabb& aabb)
	{
		aabb.min = { INFINITY, INFINITY, INFINITY };
		aabb.max = { -INFINITY, -INFINITY, -INFINITY };

		bool updated{};

		for (auto& el : elements) {
			if (el.type != ui::operation_modes::modes::surfride_editor::SurfRideElement::Type::CAST)
				continue;

			if (el.runtimePath)
				if (auto* runtimeCast = ResolveRuntimeCastPath(*context.gocSprite->GetProject(), el.runtimePath.value()))
					updated |= context.UpdateAabb(runtimeCast, aabb);
		}

		return updated;
	}
};

template<> struct SelectionTransformationBehaviorTraits<ui::operation_modes::modes::surfride_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::surfride_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	static constexpr bool Projective = true;
	bool HasTransform(ui::operation_modes::modes::surfride_editor::SurfRideElement element) { return element.type == ui::operation_modes::modes::surfride_editor::SurfRideElement::Type::CAST && element.runtimePath.has_value(); }
	bool IsRoot(ui::operation_modes::modes::surfride_editor::SurfRideElement element) { return context.ResolveRuntimeCast(element)->parentCast == nullptr; }
	ui::operation_modes::modes::surfride_editor::SurfRideElement GetParent(ui::operation_modes::modes::surfride_editor::SurfRideElement element) { return *context.ResolveRuntimeCast(element)->parentCast; }
	Eigen::Projective3f GetSelectionSpaceTransform(ui::operation_modes::modes::surfride_editor::SurfRideElement element) const { return context.GetFullCastTransform(context.ResolveRuntimeCast(element)); }
	void SetSelectionSpaceTransform(ui::operation_modes::modes::surfride_editor::SurfRideElement element, const Eigen::Projective3f& transform) {
		auto& cast = *context.ResolveCast(element);
		auto& layer = *context.FindCastLayer(cast.id);

		size_t castIndex = &cast - layer.casts;

		auto* parentCast = context.ResolveRuntimeCast(element)->parentCast;

		Eigen::Projective3f parentSelectionSpaceTransform = parentCast == nullptr ? Eigen::Projective3f::Identity() : context.GetFullCastTransform(parentCast);
		csl::math::Vector3 newPos = (parentSelectionSpaceTransform.inverse() * transform * Eigen::AlignedVector3f::Zero().homogeneous()).hnormalized();

		if (layer.Is3D())
			layer.transforms.transforms3d[castIndex].position = newPos;
		else
			layer.transforms.transforms2d[castIndex].position = { newPos.x(), newPos.y() };

		context.ApplyTransformChange(cast);
	}
};

template<> struct ScreenSpaceManipulationBehaviorTraits<ui::operation_modes::modes::surfride_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::surfride_editor::Context> {
	Eigen::AlignedVector3f ImGuiToSelectionSpace(const ImVec2 vec) {
		auto res = ImGuiAbsoluteCoordsToNDC(vec);

		return { res.x(), res.y(), 0.0f };
	}
};

#include <ui/operation-modes/behaviors/Selection.h>
#include <ui/operation-modes/behaviors/SelectionAabb.h>
#include <ui/operation-modes/behaviors/SelectionVisual.h>
#include <ui/operation-modes/behaviors/SelectionMousePicking.h>
#include <ui/operation-modes/behaviors/SelectionTransformation.h>
#include <ui/operation-modes/behaviors/MousePicking.h>
#include <ui/operation-modes/behaviors/ScreenSpaceManipulation.h>
#include <ui/operation-modes/behaviors/Delete.h>
