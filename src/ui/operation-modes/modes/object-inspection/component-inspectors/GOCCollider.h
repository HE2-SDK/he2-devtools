#pragma once

void RenderComponentInspector(hh::physics::GOCCollider& component);
void RenderComponentInspector(hh::physics::GOCSphereCollider& component);
void RenderComponentInspector(hh::physics::GOCBoxCollider& component);
void RenderComponentInspector(hh::physics::GOCCapsuleCollider& component);
void RenderComponentInspector(hh::physics::GOCCylinderCollider& component);
#ifndef DEVTOOLS_TARGET_SDK_wars
void RenderComponentInspector(hh::physics::GOCMeshCollider& component);
void RenderComponentInspector(hh::physics::GOCHeightFieldCollider& component);
#endif
