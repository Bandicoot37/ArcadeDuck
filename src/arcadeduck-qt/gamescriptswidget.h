// SPDX-License-Identifier: GPL-3.0-only
// Per-game script configuration UI. Runtime execution is implemented separately.
#pragma once

#include <QtWidgets/QWidget>
#include <string>

class QListWidget;
class QPushButton;
class SettingsWindow;

class GameScriptsWidget final : public QWidget
{
  Q_OBJECT
public:
  GameScriptsWidget(SettingsWindow* dialog, const std::string& game_id, QWidget* parent = nullptr);

private Q_SLOTS:
  void addScript();
  void removeScript();
  void scriptItemChanged(class QListWidgetItem* item);

private:
  void loadScripts();
  void saveScripts();

  SettingsWindow* m_dialog = nullptr;
  std::string m_game_id;
  QListWidget* m_scripts = nullptr;
  QPushButton* m_add = nullptr;
  QPushButton* m_remove = nullptr;
};
