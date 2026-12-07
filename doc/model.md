::: mermaid

graph TD
Start --> CheckHourView
CheckHourView --> |Ja| SetMaxValues1
CheckHourView --> |Nee| SetMaxValues24
SetMaxValues1 --> CalculateHouses
SetMaxValues24 --> CalculateHouses
CalculateHouses --> CalculateAccus
CalculateAccus --> CalculateWindmills
CalculateWindmills --> CalculateGrids
CalculateGrids --> CalculateKPIs
CalculateKPIs --> ShowVisualizations
ShowVisualizations --> End

End
