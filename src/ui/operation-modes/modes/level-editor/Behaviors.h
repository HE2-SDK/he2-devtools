#pragma once
#include <utilities/math/Ray.h>
#include <utilities/math/Frustum.h>
#include <utilities/ObjectDataUtils.h>
#include <utilities/BoundingBoxes.h>
#include <ui/operation-modes/OperationMode.h>
#include <ui/operation-modes/behaviors/ForwardDeclarations.h>
#include "Context.h"

template<> struct MousePickingPhysicsBehaviorTraits<ui::operation_modes::modes::level_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::level_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	using ObjectType = hh::game::ObjectData*;
	const char* GetObjectName(hh::game::ObjectData* obj) { return obj->name; }
	hh::game::ObjectData* GetObjectForGameObject(hh::game::GameObject* obj) { return obj->GetWorldObjectStatus()->objectData; }
	bool IsSelectable(hh::game::GameObject* obj) {
		auto* focusedChunk = context.GetFocusedChunk();

		if (!focusedChunk)
			return false;

		auto* status = obj->GetWorldObjectStatus();

		return status != nullptr && focusedChunk->GetObjectIndexByObjectData(status->objectData) != -1;
	}
	void GetFrustumResults(const Frustum& frustum, csl::ut::MoveArray<hh::game::ObjectData*>& results) {
		auto* focusedChunk = context.GetFocusedChunk();

		if (!focusedChunk)
			return;

		for (auto* layer : focusedChunk->GetLayers())
			for (auto* object : layer->GetResource()->GetObjects())
				if (frustum.Test(object->transform.position))
					results.push_back(object);
	}
};

#include <ui/operation-modes/behaviors/prefabs/MousePickingPhysics.h>

template<> struct MousePicking3DBehaviorTraits<ui::operation_modes::modes::level_editor::Context> : MousePickingPhysicsMousePicking3DBehaviorTraitsImpl<ui::operation_modes::modes::level_editor::Context> {
	using MousePickingPhysicsMousePicking3DBehaviorTraitsImpl::MousePickingPhysicsMousePicking3DBehaviorTraitsImpl;
};

#include <ui/operation-modes/behaviors/prefabs/MousePicking3DCameraManagerCameraProvider.h>

template<> struct MousePicking3DCameraProvider<ui::operation_modes::modes::level_editor::Context> : MousePicking3DCameraManagerCameraProvider<ui::operation_modes::modes::level_editor::Context> {
	using MousePicking3DCameraManagerCameraProvider::MousePicking3DCameraManagerCameraProvider;
};

#include <ui/operation-modes/behaviors/prefabs/MousePicking3D.h>

template<> struct MousePickingBehaviorTraits<ui::operation_modes::modes::level_editor::Context> : MousePicking3DMousePickingBehaviorTraitsImpl<ui::operation_modes::modes::level_editor::Context> {
	using MousePicking3DMousePickingBehaviorTraitsImpl::MousePicking3DMousePickingBehaviorTraitsImpl;
};

#if !defined(DEVTOOLS_TARGET_SDK_rangers) && !defined(DEVTOOLS_TARGET_SDK_hite)
namespace app::gfx {
	class GOCVisualGeometryInstance : public hh::game::GOComponent {
#ifdef DEVTOOLS_TARGET_SDK_wars
		GOCOMPONENT_CLASS_DECLARATION_INLINE_GETCLASS(GOCVisualGeometryInstance)
#else
		GOCOMPONENT_CLASS_DECLARATION(GOCVisualGeometryInstance)
#endif
	};
}
#endif

struct ClipboardEntry {
	ui::operation_modes::modes::level_editor::Context& context;
	hh::game::ObjectData* proto;

	ClipboardEntry(ui::operation_modes::modes::level_editor::Context& context, hh::game::ObjectData* proto) : context{ context }, proto{ context.CopyObjectForClipboard(proto) } {}
	ClipboardEntry(const ClipboardEntry& other) : context{ other.context }, proto{ context.CopyObjectForClipboard(other.proto) } {}
	ClipboardEntry(ClipboardEntry&& other) noexcept : context{ other.context }, proto{ other.proto } { other.proto = nullptr; }
	~ClipboardEntry() { context.TerminateClipboardObject(proto); }
};

template<> struct SelectionBehaviorTraits<ui::operation_modes::modes::level_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::level_editor::Context> {
	using ObjectType = hh::game::ObjectData*;
};

template<> struct SelectionAabbBehaviorTraits<ui::operation_modes::modes::level_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::level_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	bool CalculateAabb(const csl::ut::MoveArray<hh::game::ObjectData*>& objects, csl::geom::Aabb& aabb) {
		return CalcApproxAabb(context.GetFocusedChunk(), objects, aabb);
	}
};

template<> struct SelectionTransformationBehaviorTraits<ui::operation_modes::modes::level_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::level_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	static constexpr bool Projective = false;
	bool HasTransform(hh::game::ObjectData* obj) { return true; }
	bool IsRoot(hh::game::ObjectData* obj) { return !obj->parentID.IsNonNull(); }
	hh::game::ObjectData* GetParent(hh::game::ObjectData* obj) { return context.GetFocusedChunk()->GetWorldObjectStatusByObjectId(obj->parentID).objectData; }
	Eigen::Affine3f GetSelectionSpaceTransform(hh::game::ObjectData* obj) const { return ObjectTransformDataToAffine3f(obj->transform); }
	void SetSelectionSpaceTransform(hh::game::ObjectData* obj, const Eigen::Affine3f& transform) {
		UpdateAbsoluteTransform(transform, *obj);
		context.RecalculateDependentTransforms(obj);
	}
};

template<> struct DeleteBehaviorTraits<ui::operation_modes::modes::level_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::level_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	void DeleteObjects(const csl::ut::MoveArray<hh::game::ObjectData*>& objects) { context.DeleteObjects(objects); }
};

template<> struct ClipboardTraits<ui::operation_modes::modes::level_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::level_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	using Entry = ClipboardEntry;
	bool IsRoot(hh::game::ObjectData* obj) { return !obj->parentID.IsNonNull(); }
	hh::game::ObjectData* GetParent(hh::game::ObjectData* obj) { return context.GetFocusedChunk()->GetWorldObjectStatusByObjectId(obj->parentID).objectData; }
	ClipboardEntry CreateClipboardEntry(hh::game::ObjectData* objData) { return { context, objData }; }
	hh::game::ObjectData* CreateObject(const ClipboardEntry& entry, std::optional<hh::game::ObjectData*> parent) {
		auto* obj = context.CopyObjectForPlacement(entry.proto);
		if (parent)
			obj->parentID = parent.value()->id;
		context.SpawnObject(obj);
		return obj;
	}
};

template<> struct ClipboardBehaviorTraits<ui::operation_modes::modes::level_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::level_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	bool CanPlace() { return context.placementTargetLayer != nullptr; }
	void DeleteObjects(const csl::ut::MoveArray<hh::game::ObjectData*>& objects) { context.DeleteObjects(objects); }
};

template<> struct ObjectLocationVisual3DBehaviorTraits<ui::operation_modes::modes::level_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::level_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	static constexpr const char* dragDropCategory = "ObjectData";
	Eigen::Affine3f GetWorldTransform(hh::game::ObjectData* object) const { return ObjectTransformDataToAffine3f(object->transform); }
	const char* GetPrimaryTag(hh::game::ObjectData* object) const { return GetObjectName(object); }
	const char* GetSecondaryTag(hh::game::ObjectData* object) const { return object->gameObjectClass; }
	template<typename F> void ForInvisibleObjects(F f) const {
		auto* focusedChunk = context.GetFocusedChunk();

		if (!focusedChunk)
			return;

		for (auto& status : focusedChunk->GetObjectStatuses()) {
			auto* gameObject = focusedChunk->GetGameObject(status.objectData);

			if (gameObject && ((!gameObject->GetComponent<hh::gfx::GOCVisual>() || gameObject->GetComponent<hh::gfx::GOCVisual>() == gameObject->GetComponent<hh::gfx::GOCVisualDebugDraw>()) 
#ifndef DEVTOOLS_TARGET_SDK_hite
				&& !gameObject->GetComponent<app::gfx::GOCVisualGeometryInstance>()
#endif
				))
				f(status.objectData);
		}
	}
	template<typename F> void ForAllObjects(F f) const {
		auto* focusedChunk = context.GetFocusedChunk();

		if (!focusedChunk)
			return;

		for (auto& status : focusedChunk->GetObjectStatuses())
			f(status.objectData);
	}
};

template<> struct PlacementBehaviorTraits<ui::operation_modes::modes::level_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::level_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	constexpr static bool is3D = true;
	bool CanPlace() const { return context.placementTargetLayer != nullptr && context.objectClassToPlace != nullptr; }
	hh::game::ObjectData* PlaceObject(csl::math::Vector3 location) { return context.SpawnObject(location); }
};

template<> struct GizmoBehaviorTraits<ui::operation_modes::modes::level_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::level_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	static constexpr bool allowTranslate = true;
	static constexpr bool allowRotate = true;
	static constexpr bool allowScale = false;
};

template<> struct DragDropPlacementBehaviorTraits<ui::operation_modes::modes::level_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::level_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	bool CanPlace() const { return context.placementTargetLayer != nullptr; }
	hh::game::ObjectData* SpawnPreviewObject(const hh::game::GameObjectClass* objectClass, const csl::math::Vector3& location) {
		auto* savedClass = context.objectClassToPlace;
		context.objectClassToPlace = objectClass;
		auto* obj = context.SpawnObject(location);
		context.objectClassToPlace = savedClass;
		return obj;
	}
	void MovePreviewObject(hh::game::ObjectData* obj, const csl::math::Vector3& location) {
		Eigen::Affine3f transform = ObjectTransformDataToAffine3f(obj->transform);
		transform.translation() = Eigen::Vector3f{ location.x(), location.y(), location.z() };
		UpdateAbsoluteTransform(transform, *obj);
		context.RecalculateDependentTransforms(obj);
	}
	void DeletePreviewObject(hh::game::ObjectData* obj) {
		csl::ut::MoveArray<hh::game::ObjectData*> objs{ hh::fnd::MemoryRouter::GetTempAllocator() };
		objs.push_back(obj);
		context.DeleteObjects(objs);
	}
};

#include <ui/operation-modes/behaviors/Clipboard.h>
#include <ui/operation-modes/behaviors/Selection.h>
#include <ui/operation-modes/behaviors/SelectionAabb.h>
#include <ui/operation-modes/behaviors/SelectionMousePicking.h>
#include <ui/operation-modes/behaviors/SelectionTransformation.h>
#include <ui/operation-modes/behaviors/SelectionVisual.h>
#include <ui/operation-modes/behaviors/Gizmo.h>
#include <ui/operation-modes/behaviors/MousePicking.h>
#include <ui/operation-modes/behaviors/Delete.h>
#include <ui/operation-modes/behaviors/Placement.h>
#include <ui/operation-modes/behaviors/GroundContextMenu.h>
#include <ui/operation-modes/behaviors/DebugCommentsVisual.h>
#include <ui/operation-modes/behaviors/ObjectLocationVisual3D.h>
#include <ui/operation-modes/behaviors/DragDropPlacement.h>
#include <ui/operation-modes/behaviors/SelectionCollider.h>
