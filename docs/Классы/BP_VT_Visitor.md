---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/patients
  - system/ui
---

# BP_VT_Visitor

**В рабочей лавке.** Силуэт в окошке и гость за прилавком используют одну текстуру персонажа. Отображение и проверку попадания выполняет ALavkaEye в VTReception.cpp. Данные визита принадлежат сессии.

Показывает в сцене человека, которому принадлежит активный визит.

## Сценарий работы

[[03 Игровые системы#Core — исследование и лечение пациента|Core]] и [[03 Игровые системы#Meta — развитие прохождения|Meta]] · Просьба и осмотр определяют цель текущего лечения. Сюжетные разговоры и исход визита связывают встречи.

При смене активного визита PresentVisitor получает VisitId и каталог. По данным визита выбирается CharacterId и загружается представление человека; завершение устаревшей загрузки игнорируется.

Клик по человеку обрабатывается через унаследованный интерфейс и собственный Interact с видом Visitor. Actor показывает активного посетителя, а данные болезни, прогресса и ресурсов хранит Session.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | [[Классы/BP_VT_Interactable\|BP_VT_Interactable]] |
| План размещения ассета | `Content/VT/Gameplay/Actors/BP_VT_Visitor.uasset` |
| Кто создаёт и хранит объект | Размещается на карте. ArchitectureTest — только карта проверки. |
| Жизненный цикл | Actor на карте. Наследует поля, GetInteractionInfo и SetInteractionFocus базы; не хранит копию лечения/Благодати. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

Унаследованы из BP_VT_Interactable: SceneRoot, Mesh, InteractionKind, TargetId, bFocused, GetInteractionInfo и SetInteractionFocus. Interact переопределён. Собственных делегатов у базы нет.

## Собственные поля

### BP_VT_Visitor.CharacterId

`Name` — Только ID отображаемой личности.

### BP_VT_Visitor.VisitorMesh

`SkeletalMeshComponent Object Reference` — Для модели человека; базовый Static Mesh скрыть/отключить.

### BP_VT_Visitor.DisplayedVisitId

`Name` — Связь представления с текущим визитом, не копия его прогресса.

## Методы и функции

### BP_VT_Visitor.Interact

`Controller: BP_VT_PlayerController → void` · Реализация [[Классы/BPI_VT_Interactable|BPI_VT_Interactable]]

Передаёт контроллеру взаимодействие с активным посетителем по типу Visitor.

### BP_VT_Visitor.PresentVisitor

`VisitId: Name, Catalog: BP_VT_ContentCatalog → void` · Custom Event

Взять CharacterId, загрузить модель/портрет; устаревшее завершение загрузки игнорировать.

**Вызов.** Контроллер при смене отображаемого визита.

## Связанные карточки

[[Классы/BP_VT_Interactable|BP_VT_Interactable]], [[Классы/BP_VT_ContentCatalog|BP_VT_ContentCatalog]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/WBP_VT_Visit|WBP_VT_Visit]].
