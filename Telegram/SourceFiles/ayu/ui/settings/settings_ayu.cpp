// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "ayu/ui/settings/settings_ayu.h"

#include "lang_auto.h"
#include "ayu/ayu_settings.h"
#include "settings/settings_common.h"
#include "styles/style_layers.h"
#include "styles/style_settings.h"
#include "ui/layers/generic_box.h"
#include "ui/vertical_list.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"

namespace Settings {

namespace {

void AddToggle(
		not_null<Ui::VerticalLayout*> container,
		rpl::producer<QString> title,
		Fn<bool()> getter,
		Fn<void(bool)> setter) {
	const auto button = AddButtonWithIcon(
		container,
		std::move(title),
		st::settingsButtonNoIcon);
	button->toggleOn(rpl::single(getter()))->toggledValue(
	) | rpl::filter([=](bool enabled) {
		return enabled != getter();
	}) | rpl::on_next([=](bool enabled) {
		setter(enabled);
	}, button->lifetime());
}

void EditDeletedMarkBox(not_null<Ui::GenericBox*> box) {
	box->setTitle(tr::lng_ayu_DeletedMarkText());
	const auto field = box->addRow(
		object_ptr<Ui::InputField>(
			box,
			st::defaultInputField,
			tr::lng_ayu_DeletedMarkText(),
			AyuSettings::getInstance().deletedMark()),
		st::boxRowPadding);
	box->setFocusCallback([=] { field->setFocusFast(); });
	const auto submit = [=] {
		AyuSettings::getInstance().setDeletedMark(field->getLastText());
		box->closeBox();
	};
	field->submits() | rpl::on_next(submit, field->lifetime());
	box->addButton(tr::lng_settings_save(), submit);
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
}

void BuildGhostEssentials(
		not_null<Ui::VerticalLayout*> container,
		not_null<Window::SessionController*> controller) {
	Ui::AddSubsectionTitle(container, tr::lng_ayu_GhostEssentialsHeader());
	Ui::AddSkip(container);

	const auto ghostToggle = AddButtonWithIcon(
		container,
		tr::lng_ayu_GhostModeToggle(),
		st::settingsButtonNoIcon);
	auto ghostActive = AyuSettings::getInstance().useGlobalGhostModeValue(
	) | rpl::map([controller](bool) {
		return AyuSettings::ghost(
			&controller->session()).ghostModeActiveValue();
	}) | rpl::flatten_latest();
	ghostToggle->toggleOn(std::move(ghostActive))->toggledChanges(
	) | rpl::filter([=](bool enabled) {
		return enabled != AyuSettings::ghost(
			&controller->session()).isGhostModeActive();
	}) | rpl::on_next([=](bool enabled) {
		AyuSettings::ghost(&controller->session()).setGhostModeEnabled(enabled);
	}, ghostToggle->lifetime());

	Ui::AddSkip(container);
	Ui::AddDividerText(container, tr::lng_ayu_GhostModeOptionShiftDescription());
	Ui::AddSkip(container);

	AddToggle(container, tr::lng_ayu_DontReadMessages(), [=] {
		return !AyuSettings::ghost(&controller->session()).sendReadMessages();
	}, [=](bool enabled) {
		AyuSettings::ghost(&controller->session()).setSendReadMessages(!enabled);
	});
	AddToggle(container, tr::lng_ayu_DontReadStories(), [=] {
		return !AyuSettings::ghost(&controller->session()).sendReadStories();
	}, [=](bool enabled) {
		AyuSettings::ghost(&controller->session()).setSendReadStories(!enabled);
	});
	AddToggle(container, tr::lng_ayu_DontSendOnlinePackets(), [=] {
		return !AyuSettings::ghost(&controller->session()).sendOnlinePackets();
	}, [=](bool enabled) {
		AyuSettings::ghost(&controller->session()).setSendOnlinePackets(!enabled);
	});
	AddToggle(container, tr::lng_ayu_DontSendUploadProgress(), [=] {
		return !AyuSettings::ghost(&controller->session()).sendUploadProgress();
	}, [=](bool enabled) {
		AyuSettings::ghost(&controller->session()).setSendUploadProgress(!enabled);
	});
	AddToggle(container, tr::lng_ayu_MarkReadAfterAction(), [=] {
		return AyuSettings::ghost(&controller->session()).markReadAfterAction();
	}, [=](bool enabled) {
		AyuSettings::ghost(&controller->session()).setMarkReadAfterAction(enabled);
	});
}

void BuildSpyEssentials(
		not_null<Ui::VerticalLayout*> container,
		not_null<Window::SessionController*> controller) {
	Ui::AddSubsectionTitle(container, tr::lng_ayu_SpyEssentialsHeader());
	Ui::AddSkip(container);

	AddToggle(container, tr::lng_ayu_SaveDeletedMessages(), [] {
		return AyuSettings::getInstance().saveDeletedMessages();
	}, [](bool enabled) {
		AyuSettings::getInstance().setSaveDeletedMessages(enabled);
	});
	AddToggle(container, tr::lng_ayu_MessageSavingSaveForBots(), [] {
		return AyuSettings::getInstance().saveForBots();
	}, [](bool enabled) {
		AyuSettings::getInstance().setSaveForBots(enabled);
	});
	AddToggle(container, tr::lng_ayu_MessageSavingExcludeBotsInGroups(), [] {
		return AyuSettings::getInstance().excludeBotsInGroups();
	}, [](bool enabled) {
		AyuSettings::getInstance().setExcludeBotsInGroups(enabled);
	});
	AddToggle(container, tr::lng_ayu_SemiTransparentDeletedMessages(), [] {
		return AyuSettings::getInstance().semiTransparentDeletedMessages();
	}, [](bool enabled) {
		AyuSettings::getInstance().setSemiTransparentDeletedMessages(enabled);
	});

	Ui::AddSkip(container);
	const auto deletedMark = AddButtonWithLabel(
		container,
		tr::lng_ayu_DeletedMarkText(),
		AyuSettings::getInstance().deletedMarkValue(),
		st::settingsButtonNoIcon);
	deletedMark->setClickedCallback([=] {
		controller->show(Box(EditDeletedMarkBox));
	});
}

} // namespace

rpl::producer<QString> AyuGhost::title() {
	return rpl::single(u"AyuGram"_q);
}

AyuGhost::AyuGhost(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller)
, _controller(controller) {
	setupContent();
}

void AyuGhost::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	build(content, [](not_null<Ui::VerticalLayout*> container,
			not_null<Window::SessionController*> controller,
			Fn<void(Type)>, rpl::producer<>) {
		BuildGhostEssentials(container, controller);
		Ui::AddSkip(container);
		BuildSpyEssentials(container, controller);
		Ui::AddSkip(container);
	});
	Ui::ResizeFitChild(this, content);
}

Type AyuGhostId() {
	return AyuGhost::Id();
}

} // namespace Settings
