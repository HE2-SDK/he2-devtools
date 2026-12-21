#pragma once
#include <utilities/BoundingBoxes.h>
#include <utilities/math/MathUtils.h>
#include <utilities/GameObjectUtils.h>
#include <ui/operation-modes/OperationMode.h>
#include <ui/operation-modes/behaviors/ForwardDeclarations.h>
#include "Context.h"

template<> struct MousePickingPhysicsBehaviorTraits<ui::operation_modes::modes::object_inspection::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::object_inspection::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	using ObjectType = hh::game::GameObject*;
	const char* GetObjectName(hh::game::GameObject* obj) { return obj->name; }
	hh::game::GameObject* GetObjectForGameObject(hh::game::GameObject* obj) { return obj; }
	bool IsSelectable(hh::game::GameObject* obj) { return true; }
	void GetFrustumResults(const Frustum& frustum, csl::ut::MoveArray<hh::game::GameObject*>& results) {
		if (auto* gameManager = hh::game::GameManager::GetInstance())
			for (auto* object : gameManager->objects)
				if (auto* gocTransform = object->GetComponent<hh::game::GOCTransform>())
					if (frustum.Test(gocTransform->GetFrame().fullTransform.position))
						results.push_back(object);
	}
};

#include <ui/operation-modes/behaviors/prefabs/MousePickingPhysics.h>

template<> struct MousePicking3DBehaviorTraits<ui::operation_modes::modes::object_inspection::Context> : MousePickingPhysicsMousePicking3DBehaviorTraitsImpl<ui::operation_modes::modes::object_inspection::Context> {
	using MousePickingPhysicsMousePicking3DBehaviorTraitsImpl::MousePickingPhysicsMousePicking3DBehaviorTraitsImpl;
};

#include <ui/operation-modes/behaviors/prefabs/MousePicking3DCameraManagerCameraProvider.h>

template<> struct MousePicking3DCameraProvider<ui::operation_modes::modes::object_inspection::Context> : MousePicking3DCameraManagerCameraProvider<ui::operation_modes::modes::object_inspection::Context> {
	using MousePicking3DCameraManagerCameraProvider::MousePicking3DCameraManagerCameraProvider;
};

#include <ui/operation-modes/behaviors/prefabs/MousePicking3D.h>

template<> struct MousePickingBehaviorTraits<ui::operation_modes::modes::object_inspection::Context> : MousePicking3DMousePickingBehaviorTraitsImpl<ui::operation_modes::modes::object_inspection::Context> {
	using MousePicking3DMousePickingBehaviorTraitsImpl::MousePicking3DMousePickingBehaviorTraitsImpl;
};

template<> struct SelectionBehaviorTraits<ui::operation_modes::modes::object_inspection::Context> {
	using ObjectType = hh::game::GameObject*;
};

template<> struct SelectionTransformationBehaviorTraits<ui::operation_modes::modes::object_inspection::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::object_inspection::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	static constexpr bool Projective = false;
	bool HasTransform(hh::game::GameObject* obj) { return obj->GetComponent<hh::game::GOCTransform>() != nullptr; }
	bool IsRoot(hh::game::GameObject* obj) { return obj->GetComponent<hh::game::GOCTransform>()->GetParent() == nullptr; }
	hh::game::GameObject* GetParent(hh::game::GameObject* obj) { return obj->GetComponent<hh::game::GOCTransform>()->GetParent()->GetOwnerGameObject(); }
	Eigen::Affine3f GetSelectionSpaceTransform(hh::game::GameObject* obj) const { return TransformToAffine3f(obj->GetComponent<hh::game::GOCTransform>()->GetFrame().fullTransform); }
	void SetSelectionSpaceTransform(hh::game::GameObject* obj, const Eigen::Affine3f& transform) {
		auto* gocTransform = obj->GetComponent<hh::game::GOCTransform>();
		auto absoluteTransform = TransformToAffine3f(gocTransform->GetFrame().fullTransform);
		auto localTransform = TransformToAffine3f(gocTransform->GetTransform());

		gocTransform->SetLocalTransform(Affine3fToTransform(localTransform * absoluteTransform.inverse() * transform));
		EnsureGOCTransformIsUpdating(*gocTransform);
	}
};

template<> struct DeleteBehaviorTraits<ui::operation_modes::modes::object_inspection::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::object_inspection::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	void DeleteObjects(const csl::ut::MoveArray<hh::game::GameObject*>& objects) {
		for (auto* obj : objects)
			obj->Kill();
	}
};

template<> struct SelectionAabbBehaviorTraits<ui::operation_modes::modes::object_inspection::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::object_inspection::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	bool CalculateAabb(const csl::ut::MoveArray<hh::game::GameObject*>& objects, csl::geom::Aabb& aabb) { return CalcApproxAabb(objects, aabb); }
};

template<> struct GizmoBehaviorTraits<ui::operation_modes::modes::object_inspection::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::object_inspection::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	static constexpr bool allowTranslate = true;
	static constexpr bool allowRotate = true;
	static constexpr bool allowScale = true;
};

#include <ui/operation-modes/behaviors/Selection.h>
#include <ui/operation-modes/behaviors/SelectionAabb.h>
#include <ui/operation-modes/behaviors/SelectionMousePicking.h>
#include <ui/operation-modes/behaviors/SelectionTransformation.h>
#include <ui/operation-modes/behaviors/SelectionVisual.h>
#include <ui/operation-modes/behaviors/Gizmo.h>
#include <ui/operation-modes/behaviors/MousePicking.h>
#include <ui/operation-modes/behaviors/Delete.h>
#include <ui/operation-modes/behaviors/GroundContextMenu.h>
#include <ui/operation-modes/behaviors/DebugCommentsVisual.h>
