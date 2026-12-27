// SPDX-License-Identifier: GPL-3.0-only
// Per-game script configuration UI. Supported Ghoul Panic frame-patch Lua subset is translated by the core runtime.
#include "gamescriptswidget.h"
#include "settingswindow.h"

#include <QtCore/QFileInfo>
#include <QtCore/QSignalBlocker>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QListWidgetItem>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

namespace
{
constexpr int MAX_GAME_SCRIPTS = 16;
constexpr auto SCRIPT_SECTION = "Scripts";

QString ScriptKey(int index, const char* suffix)
{
  return QStringLiteral("Script%1%2").arg(index).arg(QLatin1String(suffix));
}
} // namespace

GameScriptsWidget::GameScriptsWidget(SettingsWindow* dialog, const std::string& game_id, QWidget* parent)
  : QWidget(parent), m_dialog(dialog), m_game_id(game_id)
{
  auto* layout = new QVBoxLayout(this);
  auto* description = new QLabel(
    tr("Scripts are stored separately for this game. Enabled scripts will be associated with this game only. "
       "This build currently supports a limited frame-based memory-patch Lua subset. Check the log for load, memory-read, and write diagnostics."),
    this);
  description->setWordWrap(true);
  layout->addWidget(description);

  m_scripts = new QListWidget(this);
  m_scripts->setSelectionMode(QAbstractItemView::SingleSelection);
  layout->addWidget(m_scripts, 1);

  auto* buttons = new QHBoxLayout();
  m_add = new QPushButton(tr("Add script..."), this);
  m_remove = new QPushButton(tr("Remove"), this);
  m_remove->setEnabled(false);
  buttons->addWidget(m_add);
  buttons->addWidget(m_remove);
  buttons->addStretch(1);
  layout->addLayout(buttons);

  connect(m_add, &QPushButton::clicked, this, &GameScriptsWidget::addScript);
  connect(m_remove, &QPushButton::clicked, this, &GameScriptsWidget::removeScript);
  connect(m_scripts, &QListWidget::itemSelectionChanged, this, [this]() {
    m_remove->setEnabled(m_scripts->currentItem() != nullptr);
  });
  connect(m_scripts, &QListWidget::itemChanged, this, &GameScriptsWidget::scriptItemChanged);
  loadScripts();
}

void GameScriptsWidget::loadScripts()
{
  // Avoid itemChanged callbacks while restoring persisted entries.
  const QSignalBlocker blocker(m_scripts);
  m_scripts->clear();
  INISettingsInterface* settings = m_dialog->getSettingsInterface();
  if (!settings)
    return;

  for (int i = 0; i < MAX_GAME_SCRIPTS; i++)
  {
    const std::string path_key = ScriptKey(i, "Path").toStdString();
    const std::string enabled_key = ScriptKey(i, "Enabled").toStdString();
    const std::optional<std::string> path = m_dialog->getStringValue(SCRIPT_SECTION, path_key.c_str(), std::nullopt);
    if (!path.has_value() || path->empty())
      continue;

    const bool enabled = m_dialog->getBoolValue(SCRIPT_SECTION, enabled_key.c_str(), false).value_or(false);
    auto* item = new QListWidgetItem(QString::fromStdString(*path), m_scripts);
    item->setFlags(item->flags() | Qt::ItemIsUserCheckable | Qt::ItemIsSelectable | Qt::ItemIsEnabled);
    item->setCheckState(enabled ? Qt::Checked : Qt::Unchecked);
    if (!QFileInfo::exists(QString::fromStdString(*path)))
      item->setToolTip(tr("File not found. The path is retained so it can be restored."));
  }
}

void GameScriptsWidget::saveScripts()
{
  INISettingsInterface* settings = m_dialog->getSettingsInterface();
  if (!settings)
    return;

  for (int i = 0; i < MAX_GAME_SCRIPTS; i++)
  {
    const std::string path_key = ScriptKey(i, "Path").toStdString();
    const std::string enabled_key = ScriptKey(i, "Enabled").toStdString();
    settings->DeleteValue(SCRIPT_SECTION, path_key.c_str());
    settings->DeleteValue(SCRIPT_SECTION, enabled_key.c_str());
  }

  for (int i = 0; i < m_scripts->count() && i < MAX_GAME_SCRIPTS; i++)
  {
    const QListWidgetItem* item = m_scripts->item(i);
    const QByteArray path = item->text().toUtf8();
    const std::string path_key = ScriptKey(i, "Path").toStdString();
    const std::string enabled_key = ScriptKey(i, "Enabled").toStdString();
    settings->SetStringValue(SCRIPT_SECTION, path_key.c_str(), path.constData());
    settings->SetBoolValue(SCRIPT_SECTION, enabled_key.c_str(), item->checkState() == Qt::Checked);
  }
  m_dialog->saveAndReloadGameSettings();
}

void GameScriptsWidget::addScript()
{
  const QStringList paths = QFileDialog::getOpenFileNames(
    this, tr("Add game scripts"), QString(), tr("Lua scripts (*.lua);;All files (*)"));
  if (paths.isEmpty())
    return;

  for (const QString& path : paths)
  {
    if (m_scripts->count() >= MAX_GAME_SCRIPTS)
    {
      QMessageBox::information(this, tr("Script limit"), tr("A game can have up to %1 scripts.").arg(MAX_GAME_SCRIPTS));
      break;
    }
    bool exists = false;
    for (int i = 0; i < m_scripts->count(); i++)
      exists |= (m_scripts->item(i)->text() == path);
    if (exists)
      continue;

    auto* item = new QListWidgetItem(path, m_scripts);
    item->setFlags(item->flags() | Qt::ItemIsUserCheckable | Qt::ItemIsSelectable | Qt::ItemIsEnabled);
    // Newly added scripts are enabled immediately; otherwise the core skips the slot.
    item->setCheckState(Qt::Checked);
  }
  saveScripts();
}

void GameScriptsWidget::removeScript()
{
  const int row = m_scripts->currentRow();
  if (row < 0)
    return;
  delete m_scripts->takeItem(row);
  saveScripts();
}

void GameScriptsWidget::scriptItemChanged(QListWidgetItem*)
{
  saveScripts();
}
