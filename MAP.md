# MAP v3 | project=DetProf-stand | entry=- | loc=54/80
# legend: U=node E=edge A=asset | col2: *=под пломбой -=живой | col5: -> = без договорных стыков (техзона) | bud:- = бюджета нет
U config detprof/config.py - 93 -> raid:off bud:- entry:no nb:seals,cli
U seals detprof/seals.py - 200 -> raid:off bud:- entry:no nb:config,cli
U cli detprof/cli.py - 236 -> raid:off bud:- entry:no nb:__main__,config,seals
U __main__ detprof/__main__.py - 7 -> raid:off bud:- entry:no nb:cli
U schema detprof/schema.py - 201 -> raid:off bud:- entry:no nb:rules
U rules detprof/rules.py - 143 -> raid:off bud:- entry:no nb:schema
U g1 detprof/g1_integrity.py - 220 -> raid:off bud:- entry:no nb:config,seals,maplib,wavelock
U maplib detprof/maplib.py - 206 -> raid:off bud:- entry:no nb:-
U fixtures detprof/fixtures.py - 249 -> raid:off bud:- entry:no nb:schema,rules
U g2 detprof/g2_contracts.py - 220 -> raid:off bud:- entry:no nb:fixtures,schema,rules
U raid detprof/raid/__init__.py - 151 -> raid:off bud:- entry:no nb:rules
U raidmain detprof/raid/__main__.py - 7 -> raid:off bud:- entry:no nb:raid
U probe detprof/probe.py - 154 -> raid:off bud:- entry:no nb:config
U bench detprof/bench.py - 250 -> raid:off bud:- entry:no nb:config,heatmap
U heatmap detprof/heatmap.py - 150 -> raid:off bud:- entry:no nb:bench,config
U g5 detprof/g5_seams.py - 199 -> raid:off bud:- entry:no nb:g2,rules,schema
U build detprof/build.py - 250 -> raid:off bud:- entry:no nb:bench,config,fixtures,heatmap,probe,seals,wavelock
U brief detprof/brief.py - 96 -> raid:off bud:- entry:no nb:config,seals,wavelock
U wavelock detprof/wavelock.py - 201 -> raid:off bud:- entry:no nb:config,seals
U restore detprof/restore.py - 2 -> raid:off bud:- entry:no nb:wavelock
U profile detprof/profile.py - 227 -> raid:off bud:- entry:no nb:config,seals
U telemetry detprof/telemetry.py - 250 -> raid:off bud:- entry:no nb:config,seals
U gcfg detprof/gladecfg.py - 71 -> raid:off bud:- entry:no nb:-
U ggate detprof/glade_gate.py - 79 -> raid:off bud:- entry:yes nb:glim,gbld,gtst,gprv,grpt
U glim detprof/glade_limits.py - 176 -> raid:off bud:- entry:no nb:gcfg
U gbld detprof/glade_build.py - 111 -> raid:off bud:- entry:no nb:gcfg
U gtst detprof/glade_tests.py - 54 -> raid:off bud:- entry:no nb:gcfg
U gprv detprof/glade_preview.py - 97 -> raid:off bud:- entry:no nb:gcfg
U grpt detprof/glade_report.py - 59 -> raid:off bud:- entry:no nb:gcfg
U gbench detprof/glade_bench.py - 80 -> raid:off bud:50 entry:yes nb:gcfg
U arigh src/physics/actor_rig.hpp - 63 -> raid:off bud:- entry:no nb:-
U arigc src/physics/actor_rig.cpp - 222 -> raid:off bud:- entry:no nb:-
U ashade src/render/actor_shade.hpp - 24 -> raid:off bud:- entry:no nb:-
U ashadec src/render/actor_shade.cpp - 104 -> raid:off bud:- entry:no nb:-
E ashadec ashade 1 # свет фигуры: реализация -> заголовок
U adraw src/render/actor_draw.hpp - 10 -> raid:off bud:- entry:no nb:-
U adrawc src/render/actor_draw.cpp - 141 -> raid:off bud:- entry:no nb:-
E adrawc adraw 1 # фигура по скелету: реализация -> заголовок
E adrawc ashade 1 # свет фигуры: отрисовка -> расчёт света
U aatom src/physics/actor_atoms.hpp - 48 -> raid:off bud:- entry:no nb:-
U aatomc src/physics/actor_atoms.cpp - 158 -> raid:off bud:- entry:no nb:-
E aatomc aatom 1 # облако атомов: реализация -> заголовок
U aafill src/physics/actor_atoms_fill.hpp - 14 -> raid:off bud:- entry:no nb:-
U aafillc src/physics/actor_atoms_fill.cpp - 246 -> raid:off bud:- entry:no nb:-
E aafillc aafill 1 # сборка атомов: реализация -> заголовок
E aatomc aafill 1 # физика атомов: якоря костей из сборки
E aafillc aatom 1 # сборка заполняет облако атомов
U apose src/physics/actor_pose.hpp - 39 -> raid:off bud:- entry:no nb:arigh
U aposec src/physics/actor_pose.cpp - 118 -> raid:off bud:- entry:no nb:apose
E aposec apose 1 # позы героя: реализация -> заголовок
E arigc apose 1 # скелет собирает позы героя
E arigh apose 1 # константы поз в заголовке рига
