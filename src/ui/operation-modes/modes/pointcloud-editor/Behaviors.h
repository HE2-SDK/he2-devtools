#pragma once
#include "Context.h"
#include "Math.h"
#include <utilities/math/Ray.h>
#include <utilities/math/Frustum.h>
#include <utilities/BoundingBoxes.h>
#include <utilities/NameHash.h>
#include <ui/Desktop.h>
#include <ui/operation-modes/OperationMode.h>
#include <ui/operation-modes/behaviors/ForwardDeclarations.h>
#include <span>

template<> struct MousePicking3DRecursiveRaycastBehaviorTraits<ui::operation_modes::modes::pointcloud_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::pointcloud_editor::Context> {
	using ObjectType = ucsl::resources::pointcloud::v2::InstanceData*;
	using LocationType = csl::math::Vector3;

	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	const char* GetObjectName(ucsl::resources::pointcloud::v2::InstanceData* object) { return object->name; }
	bool IsSelectable(ucsl::resources::pointcloud::v2::InstanceData* object) { return true; }
	bool Intersects(ucsl::resources::pointcloud::v2::InstanceData* object, const Ray3f& ray) { return false; }
	void GetRootObjects(csl::ut::MoveArray<ucsl::resources::pointcloud::v2::InstanceData*>& rootObjects) {}
	void GetChildren(ucsl::resources::pointcloud::v2::InstanceData* object, csl::ut::MoveArray<ucsl::resources::pointcloud::v2::InstanceData*>& children) {}
	void GetFrustumResults(const Frustum& frustum, csl::ut::MoveArray<ucsl::resources::pointcloud::v2::InstanceData*>& results) {
		if (context.resource == nullptr)
			return;

		for (auto& instance : std::span(context.resource->pointcloudData->instances, context.resource->pointcloudData->instanceCount)) {
			if (frustum.Test(instance.position))
				results.push_back(&instance);
		}
	}
};

#include <ui/operation-modes/behaviors/prefabs/MousePicking3DRecursiveRaycastWithPhysicsLocation.h>

template<> struct MousePicking3DBehaviorTraits<ui::operation_modes::modes::pointcloud_editor::Context> : MousePicking3DRecursiveRaycastWithPhysicsLocationMousePicking3DBehaviorTraitsImpl<ui::operation_modes::modes::pointcloud_editor::Context> {
	using MousePicking3DRecursiveRaycastWithPhysicsLocationMousePicking3DBehaviorTraitsImpl::MousePicking3DRecursiveRaycastWithPhysicsLocationMousePicking3DBehaviorTraitsImpl;
};

#include <ui/operation-modes/behaviors/prefabs/MousePicking3DCameraManagerCameraProvider.h>

template<> struct MousePicking3DCameraProvider<ui::operation_modes::modes::pointcloud_editor::Context> : MousePicking3DCameraManagerCameraProvider<ui::operation_modes::modes::pointcloud_editor::Context> {
	using MousePicking3DCameraManagerCameraProvider::MousePicking3DCameraManagerCameraProvider;
};

#include <ui/operation-modes/behaviors/prefabs/MousePicking3D.h>

template<> struct MousePickingBehaviorTraits<ui::operation_modes::modes::pointcloud_editor::Context> : MousePicking3DMousePickingBehaviorTraitsImpl<ui::operation_modes::modes::pointcloud_editor::Context> {
	using MousePicking3DMousePickingBehaviorTraitsImpl::MousePicking3DMousePickingBehaviorTraitsImpl;
};

template<> struct SelectionBehaviorTraits<ui::operation_modes::modes::pointcloud_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::pointcloud_editor::Context> {
	using ObjectType = ucsl::resources::pointcloud::v2::InstanceData*;
};

template<> struct SelectionTransformationBehaviorTraits<ui::operation_modes::modes::pointcloud_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::pointcloud_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	static constexpr bool Projective = false;
	bool HasTransform(ucsl::resources::pointcloud::v2::InstanceData* obj) { return true; }
	bool IsRoot(ucsl::resources::pointcloud::v2::InstanceData* obj) { return true; }
	ucsl::resources::pointcloud::v2::InstanceData* GetParent(ucsl::resources::pointcloud::v2::InstanceData* obj) { return nullptr; }
	Eigen::Affine3f GetSelectionSpaceTransform(ucsl::resources::pointcloud::v2::InstanceData* obj) const { return ui::operation_modes::modes::pointcloud_editor::GetInstanceTransform(*obj); }
	void SetSelectionSpaceTransform(ucsl::resources::pointcloud::v2::InstanceData* obj, const Eigen::Affine3f& transform) {
		ui::operation_modes::modes::pointcloud_editor::UpdateInstanceTransform(*obj, transform);
		context.TransformUpdate(*obj, transform);
	}
};

template<> struct SelectionAabbBehaviorTraits<ui::operation_modes::modes::pointcloud_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::pointcloud_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	bool CalculateAabb(const csl::ut::MoveArray<ucsl::resources::pointcloud::v2::InstanceData*>& objects, csl::geom::Aabb& aabb) {
		aabb = csl::geom::Aabb{ { INFINITY, INFINITY, INFINITY },{ -INFINITY, -INFINITY, -INFINITY } };

		if (objects.size() == 0)
			return false;

		// TODO: Split this off, possibly via making child classes of this editor
		if (context.pcType == app::gfx::ResPointcloudModel::GetTypeInfo()) {
			if (auto* terrainGround = hh::game::GameManager::GetInstance()->GetGameObject("TerrainGround")) {
				for (auto* instance : objects) {
					char name[0x80];
					snprintf(name, sizeof(name), "%s.%p", instance->name, &*context.resource);
					if (auto* gocVisualModel = terrainGround->GetComponent<hh::gfx::GOCVisualModel>(name_hash(name)))
						AddAabb(aabb, gocVisualModel->transformedAabb);
					else {
						snprintf(name, sizeof(name), "%s.%p", instance->resourceName, &*context.resource);
						if (auto* gocVisualModel = terrainGround->GetComponent<hh::gfx::GOCVisualModel>(name_hash(name)))
							AddAabb(aabb, gocVisualModel->transformedAabb);
					}
				}
			}
		}
		else {
			for (auto* instance : objects)
				aabb.AddPoint(instance->position);
		}

		return true;
	}
};

template<> struct ObjectLocationVisual3DBehaviorTraits<ui::operation_modes::modes::pointcloud_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::pointcloud_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	static constexpr const char* dragDropCategory = nullptr;
	Eigen::Affine3f GetWorldTransform(ucsl::resources::pointcloud::v2::InstanceData* object) const { return ui::operation_modes::modes::pointcloud_editor::GetInstanceTransform(*object); }
	const char* GetPrimaryTag(ucsl::resources::pointcloud::v2::InstanceData* object) const { return object->name; }
	const char* GetSecondaryTag(ucsl::resources::pointcloud::v2::InstanceData* object) const { return object->resourceName; }
	template<typename F> void ForInvisibleObjects(F f) const {
		if (context.resource == nullptr)
			return;

		if (auto* data = context.resource->pointcloudData)
			for (auto& instance : std::span(data->instances, data->instanceCount))
				f(&instance);
	}
	template<typename F> void ForAllObjects(F f) const {
		if (context.resource == nullptr)
			return;

		if (auto* data = context.resource->pointcloudData)
			for (auto& instance : std::span(data->instances, data->instanceCount))
				f(&instance);
	}
};

template<> struct GizmoBehaviorTraits<ui::operation_modes::modes::pointcloud_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::pointcloud_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	static constexpr bool allowTranslate = true;
	static constexpr bool allowRotate = true;
	static constexpr bool allowScale = true;
};

template<> struct PlacementBehaviorTraits<ui::operation_modes::modes::pointcloud_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::pointcloud_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	constexpr static bool is3D = true;
	bool CanPlace() const { return true; }
	ucsl::resources::pointcloud::v2::InstanceData* PlaceObject(const csl::math::Vector3& location) {
		return context.AddInstance(location);
	}
};

template<> struct DeleteBehaviorTraits<ui::operation_modes::modes::pointcloud_editor::Context> : BehaviorTraitsImpl<ui::operation_modes::modes::pointcloud_editor::Context> {
	using BehaviorTraitsImpl::BehaviorTraitsImpl;
	void DeleteObjects(const csl::ut::MoveArray<ucsl::resources::pointcloud::v2::InstanceData*>& objects) {
		for (auto* obj : objects)
			context.RemoveInstance(*obj);
	}
};

#include <ui/operation-modes/behaviors/Selection.h>
#include <ui/operation-modes/behaviors/SelectionAabb.h>
#include <ui/operation-modes/behaviors/SelectionTransformation.h>
#include <ui/operation-modes/behaviors/SelectionVisual.h>
#include <ui/operation-modes/behaviors/ObjectLocationVisual3D.h>
#include <ui/operation-modes/behaviors/Gizmo.h>
#include <ui/operation-modes/behaviors/MousePicking.h>
#include <ui/operation-modes/behaviors/SelectionMousePicking.h>
#include <ui/operation-modes/behaviors/GroundContextMenu.h>
#include <ui/operation-modes/behaviors/Placement.h>
#include <ui/operation-modes/behaviors/Delete.h>
