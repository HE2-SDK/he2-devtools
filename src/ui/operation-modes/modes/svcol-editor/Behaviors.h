#pragma once
#include "Context.h"
#include <utilities/math/Ray.h>
#include <utilities/math/Frustum.h>
#include <utilities/BoundingBoxes.h>
#include <ui/Desktop.h>
#include <ui/operation-modes/OperationMode.h>
#include <ui/operation-modes/behaviors/ForwardDeclarations.h>
#include <span>

template<> struct MousePicking3DRecursiveRaycastBehaviorTraits<ui::operation_modes::modes::svcol_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::svcol_editor::Context> {
	using ObjectType = ucsl::resources::svcol::v1::ShapeData*;
	using LocationType = csl::math::Vector3;

	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	const char* GetObjectName(ucsl::resources::svcol::v1::ShapeData* object) { return object->name; }
	bool IsSelectable(ucsl::resources::svcol::v1::ShapeData* object) { return true; }
	bool Intersects(ucsl::resources::svcol::v1::ShapeData* object, const Ray3f& ray) { return false; }
	void GetRootObjects(csl::ut::MoveArray<ucsl::resources::svcol::v1::ShapeData*>& rootObjects) {}
	void GetChildren(ucsl::resources::svcol::v1::ShapeData* object, csl::ut::MoveArray<ucsl::resources::svcol::v1::ShapeData*>& children) {}
	void GetFrustumResults(const Frustum& frustum, csl::ut::MoveArray<ucsl::resources::svcol::v1::ShapeData*>& results) {
		if (context.resource == nullptr)
			return;

		for (auto& shape : std::span(context.resource->svColData->shapes, context.resource->svColData->shapeCount)) {
			if (frustum.Test(shape.position))
				results.push_back(&shape);
		}
	}
};

#include <ui/operation-modes/behaviors/prefabs/MousePicking3DRecursiveRaycastWithPhysicsLocation.h>

template<> struct MousePicking3DBehaviorTraits<ui::operation_modes::modes::svcol_editor::Context> : MousePicking3DRecursiveRaycastWithPhysicsLocationMousePicking3DBehaviorTraitsImpl<ui::operation_modes::modes::svcol_editor::Context> {
	using MousePicking3DRecursiveRaycastWithPhysicsLocationMousePicking3DBehaviorTraitsImpl::MousePicking3DRecursiveRaycastWithPhysicsLocationMousePicking3DBehaviorTraitsImpl;
};

#include <ui/operation-modes/behaviors/prefabs/MousePicking3DCameraManagerCameraProvider.h>

template<> struct MousePicking3DCameraProvider<ui::operation_modes::modes::svcol_editor::Context> : MousePicking3DCameraManagerCameraProvider<ui::operation_modes::modes::svcol_editor::Context> {
	using MousePicking3DCameraManagerCameraProvider::MousePicking3DCameraManagerCameraProvider;
};

#include <ui/operation-modes/behaviors/prefabs/MousePicking3D.h>

template<> struct MousePickingBehaviorTraits<ui::operation_modes::modes::svcol_editor::Context> : MousePicking3DMousePickingBehaviorTraitsImpl<ui::operation_modes::modes::svcol_editor::Context> {
	using MousePicking3DMousePickingBehaviorTraitsImpl::MousePicking3DMousePickingBehaviorTraitsImpl;
};

template<> struct SelectionBehaviorTraits<ui::operation_modes::modes::svcol_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::svcol_editor::Context> {
	using ObjectType = ucsl::resources::svcol::v1::ShapeData*;
};

template<> struct SelectionTransformationBehaviorTraits<ui::operation_modes::modes::svcol_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::svcol_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	static constexpr bool Projective = false;
	bool HasTransform(ucsl::resources::svcol::v1::ShapeData* obj) { return true; }
	bool IsRoot(ucsl::resources::svcol::v1::ShapeData* obj) { return true; }
	ucsl::resources::svcol::v1::ShapeData* GetParent(ucsl::resources::svcol::v1::ShapeData* obj) { return nullptr; }
	Eigen::Affine3f GetSelectionSpaceTransform(ucsl::resources::svcol::v1::ShapeData* obj) const { return Eigen::Affine3f{ Eigen::Translation3f{ obj->position } * obj->rotation }; }
	void SetSelectionSpaceTransform(ucsl::resources::svcol::v1::ShapeData* obj, const Eigen::Affine3f& transform) {
		obj->position = csl::math::Position{ transform.translation() };
		obj->rotation = csl::math::Rotation{ transform.rotation() };
	}
};

template<> struct SelectionAabbBehaviorTraits<ui::operation_modes::modes::svcol_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::svcol_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	bool CalculateAabb(const csl::ut::MoveArray<ucsl::resources::svcol::v1::ShapeData*>& objects, csl::geom::Aabb& aabb) {
		aabb = csl::geom::Aabb{ { INFINITY, INFINITY, INFINITY },{ -INFINITY, -INFINITY, -INFINITY } };

		if (objects.size() == 0)
			return false;

		for (auto* shape : objects)
			AddAabb(aabb, ui::operation_modes::modes::svcol_editor::Context::CalculateAabb(*shape));

		return true;
	}
};

template<> struct GizmoBehaviorTraits<ui::operation_modes::modes::svcol_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::svcol_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	static constexpr bool allowTranslate = true;
	static constexpr bool allowRotate = true;
	static constexpr bool allowScale = false;
};

template<> struct PlacementBehaviorTraits<ui::operation_modes::modes::svcol_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::svcol_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	constexpr static bool is3D = true;
	bool CanPlace() const { return true; }
	ucsl::resources::svcol::v1::ShapeData* PlaceObject(const csl::math::Vector3& location) {
		return context.AddShape(location);
	}
};

template<> struct DeleteBehaviorTraits<ui::operation_modes::modes::svcol_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::svcol_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	void DeleteObjects(const csl::ut::MoveArray<ucsl::resources::svcol::v1::ShapeData*>& objects) {
		for (auto* obj : objects)
			context.RemoveShape(*obj);
	}
};

#include <ui/operation-modes/behaviors/Selection.h>
#include <ui/operation-modes/behaviors/SelectionAabb.h>
#include <ui/operation-modes/behaviors/SelectionTransformation.h>
#include <ui/operation-modes/behaviors/SelectionVisual.h>
#include <ui/operation-modes/behaviors/Gizmo.h>
#include <ui/operation-modes/behaviors/MousePicking.h>
#include <ui/operation-modes/behaviors/SelectionMousePicking.h>
#include <ui/operation-modes/behaviors/GroundContextMenu.h>
#include <ui/operation-modes/behaviors/Placement.h>
#include <ui/operation-modes/behaviors/Delete.h>
