# сохраняем changelog: sdk по умолчанию удаляет все записи
%global _changelog_trimage 0

Name:       ru.auroraaihub.aurora_ai_hub
Summary:    Локальная платформа для работы с ИИ-моделями
Version:    0.1
Release:    10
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
Есть локальный llama-server, потоковый чат с историей SQLite.
Скачивание моделей не подключено.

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
* Thu Dec 10 2026 Aurora AI Hub contributors - 0.1-10
- remove disallowed Obsoletes metadata; AI Notes is no longer packaged

* Thu Dec 10 2026 Aurora AI Hub contributors - 0.1-9
- remove the experimental AI Notes client and D-Bus summary prototype

* Wed Dec 09 2026 Aurora AI Hub contributors - 0.1-8
- preserve complete summaries with 32 tokens and allow longer inference on emulators

* Wed Dec 09 2026 Aurora AI Hub contributors - 0.1-7
- reduce D-Bus summary generation budget and allow longer inference on emulators

* Wed Dec 09 2026 Aurora AI Hub contributors - 0.1-6
- bound D-Bus summaries to 32 deterministic tokens and align client/server timeouts

* Wed Dec 09 2026 Aurora AI Hub contributors - 0.1-5
- package the latest D-Bus client timeout and completion handling

* Tue Dec 08 2026 Aurora AI Hub contributors - 0.1-4
- compile the AI Notes QML resource into the application

* Tue Dec 08 2026 Aurora AI Hub contributors - 0.1-3
- make AI Notes use the native Aurora application setup and non-blocking D-Bus calls
- add D-Bus contract checks and align AI Notes package metadata with Aurora policy
- remove the unused RPATH from the AI Notes executable

* Sun Dec 06 2026 Aurora AI Hub contributors - 0.1-2
- add D-Bus API prototype and standalone AI Notes package
- register the exported interface and Sailjail client permission

* Tue Dec 01 2026 Aurora AI Hub contributors - 0.1-1
- connect pinned local runtime, streaming chat and SQLite history
- preserve and recover model storage; terminate orphan runtime
- add persistent local GGUF import with progress and cancellation
- package the model and chat UI with demonstration data
