# сохраняем changelog: sdk по умолчанию удаляет все записи
%global _changelog_trimage 0

Name:       ru.auroraaihub.aurora_ai_hub
Summary:    Локальная платформа для работы с ИИ-моделями
Version:    0.1
Release:    2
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
BuildRequires:  pkgconfig(Qt5DBus)

%description
Интерфейс управления локальными ИИ-моделями для ОС Аврора.
Поддерживаются импорт локальных GGUF и постоянный список моделей.
Есть локальный llama-server, потоковый чат с историей SQLite и D-Bus API.
Скачивание моделей не подключено.

%package -n ru.auroraaihub.smart_notes
Summary:    Пример приложения AI-Заметки для Aurora AI Hub
Requires:   sailfishsilica-qt5 >= 0.10.9

%description -n ru.auroraaihub.smart_notes
Отдельное приложение AI-Заметки для сокращения текста с помощью локальной модели Aurora AI Hub.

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

%files -n ru.auroraaihub.smart_notes
%defattr(-,root,root,-)
%{_bindir}/ru.auroraaihub.smart_notes
%{_datadir}/applications/ru.auroraaihub.smart_notes.desktop
%{_datadir}/icons/hicolor/*/apps/ru.auroraaihub.smart_notes.png

%changelog
* Sun Dec 06 2026 Aurora AI Hub contributors - 0.1-2
- add D-Bus API prototype and standalone AI Notes package
- register the exported interface and Sailjail client permission

* Tue Dec 01 2026 Aurora AI Hub contributors - 0.1-1
- connect pinned local runtime, streaming chat and SQLite history
- preserve and recover model storage; terminate orphan runtime
- add persistent local GGUF import with progress and cancellation
- package the model and chat UI with demonstration data
