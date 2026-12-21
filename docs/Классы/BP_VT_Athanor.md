---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/alchemy
---

# BP_VT_Athanor

**Рабочая сборка 1.5.** Экран рисует `UVTWorkshopRoot::PaintAthanor` в `VTAthanor.cpp`. Вход через «Лечить» и выход обслуживают `ALavkaEye` и `UVTRunSession`. Отдельный Blueprint Атанора пока не создаётся. Ниже описана целевая архитектура смешивания.

Открывает экран опыта и показывает выбранные вещества в слотах атанора.

## Сценарий работы

[[03 Игровые системы#Core — исследование и лечение пациента|Core]] · Подготовка состава и исполнение выбранного опыта.

После принятого изменения состава контроллер вызывает SyncSlots. Атанор сопоставляет вещества со слотами и при необходимости анимирует их визуальные копии от текущих положений к новым.

UpdateSlotAnimation и FinishSlotAnimation обслуживают Timeline и не применяют лечение. Нажатие огня проходит через контроллер к сессии. ResetSlotPresentation очищает старый показ при новом запуске или смене карты.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | [[Классы/BP_VT_Interactable\|BP_VT_Interactable]] |
| План размещения ассета | `Content/VT/Gameplay/Actors/BP_VT_Athanor.uasset` |
| Кто создаёт и хранит объект | Размещается на карте. ArchitectureTest — только карта проверки. |
| Жизненный цикл | Actor на карте. Наследует поля, GetInteractionInfo и SetInteractionFocus базы; не хранит копию лечения/Благодати. |
| Раздел | [[Разделы/05. Система приготовления смесей и проб\|Система приготовления смесей и проб]] |

Унаследованы из BP_VT_Interactable: SceneRoot, Mesh, InteractionKind, TargetId, bFocused, GetInteractionInfo и SetInteractionFocus. Interact переопределён. Собственных делегатов у базы нет.

## Собственные поля

### BP_VT_Athanor.SlotAnchors

`Array<SceneComponent Object Reference>` — Пять точек слотов, заданных в BP.

### BP_VT_Athanor.SlotPieces

`Array<StaticMeshComponent Object Reference>` — Пять визуальных копий; collision выключен.

### BP_VT_Athanor.SlotAssignments

`Map<E_VT_Substance,Integer>` — Визуальное соответствие вещество → свободный слот; не влияет на расчёт.

### BP_VT_Athanor.MoveStarts

`Map<Integer,Transform>` — Начальные мировые Transform движущихся копий.

### BP_VT_Athanor.MoveTargets

`Map<Integer,Transform>` — Целевые мировые Transform.

### BP_VT_Athanor.SlotMoveTimeline

`TimelineComponent Object Reference` — Компонент Timeline с Float Alpha 0..1.

### BP_VT_Athanor.MoveDuration

`Float` — 0.25 секунды — настраиваемый стартовый параметр анимации.

### BP_VT_Athanor.PresentationRunId

`Guid` — Защита от анимации предыдущего запуска.

### BP_VT_Athanor.PresentationRevision

`Integer` — Последняя отображённая ревизия.

## Методы и функции

[[Классы/BP_VT_Athanor#BP_VT_Athanor.Interact|Interact]] · [[Классы/BP_VT_Athanor#BP_VT_Athanor.SyncSlots|SyncSlots]] · [[Классы/BP_VT_Athanor#BP_VT_Athanor.UpdateSlotAnimation|UpdateSlotAnimation]] · [[Классы/BP_VT_Athanor#BP_VT_Athanor.FinishSlotAnimation|FinishSlotAnimation]] · [[Классы/BP_VT_Athanor#BP_VT_Athanor.ResetSlotPresentation|ResetSlotPresentation]]

### BP_VT_Athanor.Interact

`Controller: BP_VT_PlayerController → void` · Реализация [[Классы/BPI_VT_Interactable|BPI_VT_Interactable]]

Передаёт контроллеру действие Athanor, чтобы открыть экран опыта.

### BP_VT_Athanor.SyncSlots

`Draft: ST_VT_ExperimentDraft, Origins: Map<E_VT_Substance,Transform>, RunId: Guid, Revision: Integer, bAnimate: Boolean → void`

Сверить выбор, удалить лишнее, новому назначить первый свободный слот; перезапустить только визуальную интерполяцию с текущих Transform.

**Вход.** `Draft` задаёт вещества в слотах. `Origins` содержит положения их сосудов. `RunId` и `Revision` относят обновление к конкретному состоянию. `bAnimate` включает перемещение визуальных копий.

**При изменении выбора.** Начинайте новую интерполяцию с текущего положения копии. Окончание анимации завершает только показ.

**Вызов.** [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.RefreshAlchemyWorld|BP_VT_PlayerController.RefreshAlchemyWorld]].

### BP_VT_Athanor.UpdateSlotAnimation

`Alpha: Float → void` · Custom Event

Custom Event от Timeline.Update; Lerp Transform и SetWorldTransform только у SlotPieces.

**Вызов.** Timeline.Update у этого атанора.

### BP_VT_Athanor.FinishSlotAnimation

`() → void` · Custom Event

Custom Event от Timeline.Finished; зафиксировать конечные визуальные позиции. Не вызывает Session и не списывает ресурсы.

**Вызов.** Timeline.Finished у этого атанора.

### BP_VT_Athanor.ResetSlotPresentation

`RunId: Guid → void`

Остановить Timeline, скрыть копии, очистить назначения и Transform; используется на новом запуске/смене карты.

**Вызов.** Сброс представления контроллером при новом запуске/смене карты.

## Связанные карточки

[[Классы/BP_VT_Interactable|BP_VT_Interactable]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/BP_VT_SubstanceJar|BP_VT_SubstanceJar]], [[Классы/WBP_VT_Athanor|WBP_VT_Athanor]].
