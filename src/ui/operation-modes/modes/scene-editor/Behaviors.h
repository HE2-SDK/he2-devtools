#pragma once
#include <ui/operation-modes/OperationMode.h>
#include <ui/operation-modes/behaviors/ForwardDeclarations.h>
#include <utilities/math/MathUtils.h>
#include "Context.h"

template<> struct SelectionBehaviorTraits<ui::operation_modes::modes::scene_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::scene_editor::Context> {
	using ObjectType = ui::operation_modes::modes::scene_editor::Selection;
};

template<> struct SelectionAabbBehaviorTraits<ui::operation_modes::modes::scene_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::scene_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	bool CalculateAabb(const csl::ut::MoveArray<ui::operation_modes::modes::scene_editor::Selection>& objects, csl::geom::Aabb& aabb) {
		return false;
	}
};

template<> struct SelectionTransformationBehaviorTraits<ui::operation_modes::modes::scene_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::scene_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	static constexpr bool Projective = false;
	bool HasTransform(ui::operation_modes::modes::scene_editor::Selection obj) { return obj.type == ui::operation_modes::modes::scene_editor::Selection::Type::SCENE_NODE; }
	bool IsRoot(ui::operation_modes::modes::scene_editor::Selection obj) { return true; }
	ui::operation_modes::modes::scene_editor::Selection GetParent(ui::operation_modes::modes::scene_editor::Selection obj) { return {}; }
	Eigen::Affine3f GetSelectionSpaceTransform(ui::operation_modes::modes::scene_editor::Selection obj) const {
		auto* node = obj.sceneNode.node;
		return TransformToAffine3f({ .position = node->position, .rotation = EulerToQuat(node->rotation), .scale = node->scale });
	}
	void SetSelectionSpaceTransform(ui::operation_modes::modes::scene_editor::Selection obj, const Eigen::Affine3f& transform) {
		csl::math::Transform transformX = Affine3fToTransform(transform);
		auto* node = obj.sceneNode.node;
		node->position = transformX.position;
		Eigen::Matrix3f absoluteRotation;
		Eigen::Matrix3f absoluteScaling;
		transform.computeRotationScaling(&absoluteRotation, &absoluteScaling);
		node->rotation = MatrixToEuler(absoluteRotation);
		node->scale = transformX.scale;
	}
};

template<> struct GizmoBehaviorTraits<ui::operation_modes::modes::scene_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::scene_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	static constexpr bool allowTranslate = true;
	static constexpr bool allowRotate = true;
	static constexpr bool allowScale = true;
};

#include <ui/operation-modes/behaviors/Selection.h>
#include <ui/operation-modes/behaviors/SelectionAabb.h>
#include <ui/operation-modes/behaviors/SelectionTransformation.h>
#include <ui/operation-modes/behaviors/Gizmo.h>
