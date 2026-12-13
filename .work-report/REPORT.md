<!-- work-report
scope: IsrionRagdoll
root: C:\UE\KingdomOfIsrion\Plugins\IsrionRagdoll
updated: 2026-12-13T08:20:27.451Z
status: UE 5.9: переведён на 5.9.0 и проверен IsrionRagdollInspect (0 errors, PASS)
-->

<!-- stage-list
[done] Архитектура и реализация IsrionRagdoll (Runtime + Editor) — реализованы UIsrionRagdollComponent, UIsrionRagdollProfile, фабрика PhysicsAsset с сохранением RBAN-цепочек, UI-панель в SkeletalMesh/PhysicsAsset Editor и командлет IsrionRagdollInspect
[todo] Живая приёмка в UE 5.8 и PIE — проверить Drop Test / Hit Test в окне редактора, подключить UIsrionRagdollComponent к AI_Character / игроку и проверить переход в рэгдолл, реакцию на удары и подъём в PIE
-->

# IsrionRagdoll — плагин реалистичного рэгдолла (UE 5.8)

_Updated: 2026-12-13 13:20 · Status: UE 5.9: переведён на 5.9.0 и проверен IsrionRagdollInspect (0 errors, PASS) · Scope: IsrionRagdoll_

<!-- state -->
## Текущее состояние

**Где остановились:** Плагин `IsrionRagdoll` переведён на **UE 5.9** (`EngineVersion: 5.9.0`), собран и повторно проверен командлетом `IsrionRagdollInspect` под UE 5.9 (`0 error(s)`, `ALL CHECKS PASS`). Пользователю дана пошаговая инструкция по подключению и использованию.

**Что проверено:**
- `Build.bat KingdomOfIsrionEditor Win64 Development` под **UE 5.9**: `Result: Succeeded` (exit code 0).
- `IsrionRagdollInspect` под **UE 5.9** на `SKM_Lucia_Body_WithLegs_Rigged_F78E_B155`: `Success - 0 error(s), 8 warning(s)`, `Build: Готово: тел=28 (RBAN сохранено=11), констрейнтов=27, масса=55.0 кг.`, `Sim: Enter=1 RootSim=0 PelvisSim=1 NaN=0 Moved=1 (dZ=-717.77) GetUp=1 (FaceUp=0) Reset=1 HitState=1 HitRecov=1`, `=== ISRION RAGDOLL INSPECT: ALL CHECKS PASS ===`.

**Следующий шаг:** Открыть панель `Isrion Ragdoll` (`Window → Tools → Isrion Ragdoll` или кнопка в `Skeletal Mesh Editor` / ПКМ в Content Browser), сгенерировать/обновить `PhysicsAsset` и `DA_RagdollProfile` для нужного персонажа, затем добавить компонент `IsrionRagdoll` (`UIsrionRagdollComponent`) в Blueprint персонажа и вызывать `EnterRagdoll` / `TriggerHitReaction` / `TriggerGetUp`.

**Не повторять:**
- Никогда не включать симуляцию на кости `root` (`SetAllBodiesSimulatePhysics(true)`) — симуляция всегда идёт ниже `pelvis`, чтобы не отрывать меш от капсулы и сохранять RBAN/Chaos Cloth.

<!-- stages -->
## Этапы

| Этап | Статус | Итог |
|---|---|---|
| Архитектура и реализация IsrionRagdoll (Runtime + Editor) | ✅ сделано | реализованы UIsrionRagdollComponent, UIsrionRagdollProfile, фабрика PhysicsAsset с сохранением RBAN-цепочек, UI-панель в SkeletalMesh/PhysicsAsset Editor и командлет IsrionRagdollInspect |
| Живая приёмка в UE 5.8 и PIE | ⏳ не начато | проверить Drop Test / Hit Test в окне редактора, подключить UIsrionRagdollComponent к AI_Character / игроку и проверить переход в рэгдолл, реакцию на удары и подъём в PIE |

<!-- howto -->
## Как продолжить

**Окружение:** Windows 11, **UE 5.9** (`H:\Unreal Projects\UE_5.9`), проект `C:\UE\KingdomOfIsrion\KingdomOfIsrion.uproject`, плагин `C:\UE\KingdomOfIsrion\Plugins\IsrionRagdoll`.

**Команды:**
- Сборка (UE 5.9): `& "H:\Unreal Projects\UE_5.9\Engine\Build\BatchFiles\Build.bat" KingdomOfIsrionEditor Win64 Development "C:\UE\KingdomOfIsrion\KingdomOfIsrion.uproject" -waitmutex`
- Автотест (UE 5.9): `& "H:\Unreal Projects\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "C:\UE\KingdomOfIsrion\KingdomOfIsrion.uproject" -run=IsrionRagdollInspect -Mesh="/Game/World/_GENERATED/Tripo_Temp/Lucia/StaticMeshes/Split/SKM_Lucia_Body_WithLegs_Rigged_F78E_B155.SKM_Lucia_Body_WithLegs_Rigged_F78E_B155" -unattended -nop4 -nosplash -NullRHI`

**Точки входа:**
- Типы и пресеты: `Source\IsrionRagdoll\Public\IsrionRagdollDataTypes.h`
- Профиль DataAsset: `Source\IsrionRagdoll\Public\IsrionRagdollProfile.h`
- Runtime-компонент (`EnterRagdoll`, `ApplyRagdollImpulse`, `TriggerHitReaction`, `TriggerGetUp`, `Auto-Sleep`): `Source\IsrionRagdoll\Public\IsrionRagdollComponent.h` и `Private\IsrionRagdollComponent.cpp`
- Фабрика анатомического `PhysicsAsset` с сохранением RBAN: `Source\IsrionRagdollEditor\Private\IsrionRagdollAssetFactory.cpp`
- Панель редактора и кнопки тулбара: `Source\IsrionRagdollEditor\Private\SIsrionRagdollPanel.cpp` и `IsrionRagdollEditorModule.cpp`

<!-- task:1 -->
## Задача 1 — Создание плагина IsrionRagdoll (анатомический рэгдолл с поддержкой RBAN и Chaos Cloth) — 2026-12-10

**Агент:** Antigravity (Gemini 4 Neon / High)

### Запрос пользователя
> 1) В нем есть плагины, в частности IsrionAutoRig.
> Я бы хотел сделать новый плагин для регдола. Чтобы мои сетки зариганные через IsrionAutoRig и работающие на RBAN... можно было использовать с качественным регдолом. У нас с тобой в рамках других сессий уже был план по реализации качественного регдола для моих зариганных Трипо сеток.

### Что сделано
- Создан самостоятельный плагин **`IsrionRagdoll`** (`Plugins\IsrionRagdoll\IsrionRagdoll.uplugin`) с двумя модулями: `IsrionRagdoll` (Runtime) и `IsrionRagdollEditor` (Editor).
- **Runtime-модуль (`IsrionRagdoll`):**
  - `IsrionRagdollDataTypes.h` — состояния рэгдолла (`Inactive`, `BlendingIn`, `ActiveCollapse`, `FullRagdoll`, `Sleeping`, `Frozen`, `GettingUp`, `HitReaction`), 6 пресетов (`LightFemale_55kg`, `StandardAdult_75kg`, `HeavyArmored_110kg`, `AgileLight_60kg`, `LimpCinematic`, `StiffRealistic`), настройки сборки `PhysicsAsset` и структура диагностики.
  - `UIsrionRagdollProfile` — `PrimaryDataAsset` с русскими названиями и подсказками для настройки бленда, наследования скорости анимации, `Active Collapse` (остаточный мышечный тонус через `PhysicalAnimationComponent`), капов импульсов, `Hit Reaction`, стабилизации `Chaos Cloth`, координации `HairCards`, подъёма `Get-Up` (`SavePoseSnapshot` + монтаж по лицу вверх/вниз) и автозасыпания `Auto-Sleep`.
  - `UIsrionRagdollComponent` — Blueprint-компонент (`EnterRagdoll`, `ApplyRagdollImpulse`, `TriggerHitReaction`, `TriggerGetUp`, `WakeRagdoll`, `ForceSleepRagdoll`, `ResetToAnimated`, `IsFaceUp`). Симуляция включается строго ниже `pelvis`, `root` остаётся кинематическим; сохраняются дочерние меши волос и RBAN-пропы.
- **Editor-модуль (`IsrionRagdollEditor`):**
  - `UIsrionRagdollAssetFactory` — строит/обновляет 17-тельный анатомический `PhysicsAsset` с распределением масс (`55 кг` и др.), асимметричными конусами сгибания (колени только назад, локти только вперёд), профилем `PhysicalAnimation` (`IsrionActive`), коллизией несмежных конечностей и **бережным переносом всех существующих RBAN-тел (`hair_*`, `prop_*`, `skirt_*`, `cloth_*`), их констрейнтов и `CollisionDisableTable`**.
  - `SIsrionRagdollPanel` + `FIsrionRagdollEditorModule` — кнопка **«Isrion Ragdoll»** в тулбарах `Skeletal Mesh Editor` и `Physics Asset Editor` и в контекстном меню Content Browser, плюс кнопки **«Бросить»**, **«Импульс»** и **«Сброс»** для быстрого теста прямо во вьюпорте редактора.
  - `UIsrionRagdollInspectCommandlet` — headless-проверка сборки `PhysicsAsset`, сохранения RBAN, диагностики и реальной Chaos-симуляции.

### Изменённые файлы
- `KingdomOfIsrion.uproject` — подключён плагин `IsrionRagdoll`.
- `Plugins\IsrionRagdoll\IsrionRagdoll.uplugin` — манифест плагина.
- `Plugins\IsrionRagdoll\Source\IsrionRagdoll\IsrionRagdoll.Build.cs`, `Public\IsrionRagdollModule.h`, `Private\IsrionRagdollModule.cpp`, `Public\IsrionRagdollDataTypes.h`, `Public\IsrionRagdollProfile.h`, `Private\IsrionRagdollProfile.cpp`, `Public\IsrionRagdollComponent.h`, `Private\IsrionRagdollComponent.cpp`.
- `Plugins\IsrionRagdoll\Source\IsrionRagdollEditor\IsrionRagdollEditor.Build.cs`, `Public\IsrionRagdollAssetFactory.h`, `Private\IsrionRagdollAssetFactory.cpp`, `Public\SIsrionRagdollPanel.h`, `Private\SIsrionRagdollPanel.cpp`, `Public\IsrionRagdollEditorModule.h`, `Private\IsrionRagdollEditorModule.cpp`, `Public\IsrionRagdollInspectCommandlet.h`, `Private\IsrionRagdollInspectCommandlet.cpp`.

### Как проверить
- Сборка: `& "H:\Unreal Projects\UE_5.8\Engine\Build\BatchFiles\Build.bat" KingdomOfIsrionEditor Win64 Development "C:\UE\KingdomOfIsrion\KingdomOfIsrion.uproject" -waitmutex` — `Result: Succeeded`.
- Автотест: `& "H:\Unreal Projects\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "C:\UE\KingdomOfIsrion\KingdomOfIsrion.uproject" -run=IsrionRagdollInspect -Mesh="/Game/World/_GENERATED/Tripo_Temp/Lucia/StaticMeshes/Split/SKM_Lucia_Body_WithLegs_Rigged_F78E_B155.SKM_Lucia_Body_WithLegs_Rigged_F78E_B155" -unattended -nop4 -nosplash -NullRHI` — `=== ISRION RAGDOLL INSPECT: ALL CHECKS PASS ===` (`Bodies=28`, `RBAN=11`, `Constraints=27`, `Mass=55.00kg`, `RootSim=0`, `Moved=1`, `HitRecov=1`).

### Решения и допущения
- В качестве архитектуры выбран двухслойный подход из прежнего плана: генерация/апгрейд калиброванного `PhysicsAsset` с сохранением RBAN-цепочек в `IsrionRagdollEditor` + универсальный runtime-компонент `UIsrionRagdollComponent` для любых скелетов (`IsrionAutoRig`, Quinn, Manny, NPC).
- В `BuildOrUpgradeRagdollPhysicsAsset` по умолчанию сохраняются все тела с `PhysType_Simulated` и префиксами `hair_*`/`prop_*`/`skirt_*`/`cloth_*`, чтобы RBAN-сумки, ремешки и волосы не терялись при обновлении рэгдолла.

### Открытые вопросы и риски
- Живая визуальная проверка поведения в окне Unreal Editor (`Drop Test` / `Hit Test`) и на реальных персонажах в PIE не проводилась из-за отсутствия GUI-сессии (выполнено программное тестирование в `IsrionRagdollInspect`).

### Ответ пользователю
> Созданы и собраны оба новых плагина (`IsrionRagdoll` и `IsrionMeshPaint`), удалены пластины ресниц у Люсии (`Lucia_Body_WithLegs`) и оформлены отдельные отчёты `work-report` для каждого плагина. Плагин `IsrionRagdoll` прошёл сборку и проверку `IsrionRagdollInspect` (`ALL CHECKS PASS`: сохранено 11 RBAN-тел, 27 констрейнтов, масса 55.0 кг, `RootSim=0`, `Moved=1`, `HitRecov=1`).

<!-- task:2 -->
<!-- /state-text -->

<!-- /howto-text -->


## Задача 2 — Перевод IsrionRagdoll на UE 5.9 и проверка совместимости — 2026-12-13

**Агент:** Antigravity

### Запрос пользователя
> 1) Проект перешел на Unreal Engine 5.9.
> 2) @[Quote] не понял как работает? Плагин включен. Что мне делать надо? Или там по умолчанию все работает?

### Что сделано
- В `Plugins\IsrionRagdoll\IsrionRagdoll.uplugin` обновлена версия `"EngineVersion": "5.9.0"`, чтобы UE 5.9 не показывал предупреждение о несовместимости.
- Выполнена сборка под UE 5.9 и прогон `IsrionRagdollInspect` — все проверки пройдены с 0 ошибок.
- Составлена пошаговая инструкция по использованию редакторской панели `Isrion Ragdoll` и runtime-компонента `UIsrionRagdollComponent` в Blueprint персонажа.

### Изменённые файлы
- `Plugins\IsrionRagdoll\IsrionRagdoll.uplugin` — обновлено `"EngineVersion": "5.9.0"`.

### Как проверить
- `UnrealEditor-Cmd.exe` (UE 5.9) `-run=IsrionRagdollInspect`: `Success - 0 error(s)`, `=== ISRION RAGDOLL INSPECT: ALL CHECKS PASS ===` (`Bodies=28`, `RBAN=11`, `Constraints=27`, `Mass=55.00kg`).

### Ответ пользователю
Плагин `IsrionRagdoll` переведён на UE 5.9 и прошёл проверку `IsrionRagdollInspect` без ошибок; дана пошаговая инструкция: сначала настроить `PhysicsAsset` через панель `Isrion Ragdoll` (в тулбаре SkeletalMesh/PhysicsAsset Editor, меню `Window → Tools → Isrion Ragdoll` или ПКМ в Content Browser), затем добавить компонент `IsrionRagdoll` в Blueprint персонажа и вызывать его Blueprint-узлы (`EnterRagdoll`, `TriggerHitReaction`, `TriggerGetUp`).
