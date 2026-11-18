import unreal,json
from pathlib import Path
report={name:unreal.WeatherEditorLibrary.inspect_weather_system('/Game/Environment/Weather/'+name) for name in ['NS_Rain','NS_Snow']}
Path(unreal.Paths.project_saved_dir(),'RainDirectionReview/asset-after.json' if 'InspectWeatherAfter' in unreal.SystemLibrary.get_command_line() else 'RainDirectionReview/asset-before.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('RAIN_ORIENTATION_INSPECTED')
