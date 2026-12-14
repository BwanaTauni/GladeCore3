# MAP v3 | project=DetProf-stand | entry=- | loc=24/80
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
