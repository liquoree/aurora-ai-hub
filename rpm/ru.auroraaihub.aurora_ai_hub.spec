# сохраняем changelog: sdk по умолчанию удаляет все записи
%global _changelog_trimage 0

%define __requires_exclude ^libruntime-manager-qt5.*$

Name:       ru.auroraaihub.aurora_ai_hub
Summary:    Локальная платформа для работы с ИИ-моделями
Version:    0.1
Release:    14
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
BuildRequires:  pkgconfig(runtime-manager-qt5)

%description
Интерфейс управления локальными ИИ-моделями для ОС Аврора.
Поддерживаются импорт локальных GGUF и постоянный список моделей.
Есть локальный llama-server, потоковый чат с историей SQLite.
Есть каталог Hugging Face, скачивание GGUF и предварительная защита RAM.

%package -n ru.auroraaihub.sut
Summary:    Офлайн-сокращение текста через Aurora AI Hub
Requires:   sailfishsilica-qt5 >= 0.10.9

%description -n ru.auroraaihub.sut
Небольшое приложение для локального сокращения текста моделью из Aurora AI Hub.

%prep
%autosetup

%build
/usr/bin/cmake -DCMAKE_VERBOSE_MAKEFILE=ON -DCMAKE_INSTALL_PREFIX:PATH=%{_prefix} -DCMAKE_SKIP_RPATH:BOOL=ON -DBUILD_SHARED_LIBS:BOOL=ON -DCMAKE_MAKE_PROGRAM:FILEPATH=/usr/bin/ninja -GNinja -S ../.. -B .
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

%files -n ru.auroraaihub.sut
%defattr(-,root,root,-)
%{_bindir}/ru.auroraaihub.sut
%{_datadir}/ru.auroraaihub.sut
%{_datadir}/applications/ru.auroraaihub.sut.desktop
%{_datadir}/icons/hicolor/86x86/apps/ru.auroraaihub.sut.png
%{_datadir}/icons/hicolor/108x108/apps/ru.auroraaihub.sut.png
%{_datadir}/icons/hicolor/128x128/apps/ru.auroraaihub.sut.png
%{_datadir}/icons/hicolor/172x172/apps/ru.auroraaihub.sut.png

%changelog
* Mon Dec 14 2026 Aurora AI Hub contributors - 0.1-14
- add Hugging Face GGUF catalog, verified downloads and device RAM checks

* Thu Dec 10 2026 Aurora AI Hub contributors - 0.1-13
- suppress the Hub window when Aurora starts the Intent handler without a GUI
- remove obsolete AI Notes RPM artifacts and stale install records

* Thu Dec 10 2026 Aurora AI Hub contributors - 0.1-12
- launch Sut UI inside the Silica ApplicationWindow
- exclude archived AI Notes build artifacts

* Thu Dec 10 2026 Aurora AI Hub contributors - 0.1-11
- add a standalone Sut text summarizer and Aurora Intent API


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
