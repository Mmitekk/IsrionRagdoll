# IsrionRagdoll (UE 5.9)

Плагин анатомического рэгдолла для Unreal Engine 5.9, совместимый с персонажами **IsrionAutoRig**, **RBAN-цепочками** (волосы, сумки, ремешки, юбки) и **Chaos Cloth**.

## Возможности
- **Editor (`IsrionRagdollEditor`):**
  - Панель **Isrion Ragdoll** (`Window → Tools → Isrion Ragdoll`, тулбар `Skeletal Mesh Editor` / `Physics Asset Editor`, ПКМ в Content Browser).
  - Генерация и апгрейд 17-тельного анатомического `PhysicsAsset` с распределением масс, асимметричными конусами суставов и **сохранением всех существующих RBAN-тел и констрейнтов**.
  - Быстрые тесты **Бросить / Импульс / Сброс** прямо во вьюпорте редактора.
  - Автотест-командлет `IsrionRagdollInspect`.
- **Runtime (`IsrionRagdoll`):**
  - `UIsrionRagdollProfile` (`PrimaryDataAsset`) и `UIsrionRagdollComponent` для Blueprint-персонажей.
  - Симуляция строго ниже `pelvis` (`root` всегда кинематический), плавный вход, наследование скорости, **Active Collapse**, **TriggerHitReaction**, **TriggerGetUp** (`PoseSnapshot` + автоопределение спина/живот), **Auto-Sleep** и стабилизация Chaos Cloth.

## Отчёт по разработке
Подробный журнал работ и проверок: [.work-report/REPORT.md](.work-report/REPORT.md).
