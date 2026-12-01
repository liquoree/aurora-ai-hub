# сохраняем changelog: sdk по умолчанию удаляет все записи
%global _changelog_trimage 0

Name:       ru.auroraaihub.aurora_ai_hub
Summary:    Локальная платформа для работы с ИИ-моделями
Version:    0.1
Release:    1
License:    BSD-3-Clause and BSD-2-Clause and MIT
URL:        https://auroraos.ru
Source0:    %{name}-%{version}.tar.bz2

Requires:   sailfishsilica-qt5 >= 0.10.9
BuildRequires:  pkgconfig(auroraapp)
BuildRequires:  pkgconfig(Qt5Core)
BuildRequires:  pkgconfig(Qt5Qml)
BuildRequires:  pkgconfig(Qt5Quick)
BuildRequires:  pkgconfig(Qt5Network)
BuildRequires:  pkgconfig(Qt5Sql)

%description
Интерфейс управления локальными ИИ-моделями для ОС Аврора.
Поддерживаются импорт локальных GGUF и постоянный список моделей.
Есть локальный llama-server и потоковый чат с историей SQLite.
Демонстрация доступна отдельно; скачивание и IPC ещё не подключены.

%prep
%autosetup

%build
%cmake -GNinja
%ninja_build

%install
%ninja_install

%files
%defattr(-,root,root,-)
%{_bindir}/%{name}
%{_libexecdir}/%{name}
%defattr(-,root,root,-)
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png

%changelog
* Tue Dec 01 2026 Aurora AI Hub contributors - 0.1-1
- connect pinned local runtime, streaming chat and SQLite history
- preserve and recover model storage; terminate orphan runtime
- add persistent local GGUF import with progress and cancellation
- package the model and chat UI with demonstration data
