# Grafos PCG de la ciudad

Este documento describe, nodo a nodo, los grafos de `Content/CityGenerator`. Los monta el código
(`Source/EgoitzPineiroToolsEditor/Private/CityContent.cpp › BuildGraphs`), así que este documento sirve
para entenderlos antes de ampliarlos. No hace falta crearlos a mano.

```
Content/CityGenerator/
├── PCG_City                 grafo principal: solo ejecuta los subgrafos
├── Subgraphs/
│   ├── SG_Streets           calzada
│   ├── SG_Crosswalks        pasos de peatones
│   ├── SG_TrafficSigns      señales de tráfico y semáforos
│   ├── SG_Blocks            manzanas (acera)
│   ├── SG_Buildings         parcelas, densidad y edificios
│   ├── SG_StreetLamps       farolas
│   ├── SG_Trees             árboles de las aceras
│   └── SG_Parks             césped, árboles y arbustos de los parques
├── Materials/               M_CityColor y sus instancias MI_*
└── Meshes/                  SM_StreetLamp, SM_Tree, SM_Bush, SM_SignCrosswalk, SM_SignYield, SM_TrafficLight

Con CARLA en el proyecto, `Materials/` tiene también `M_CityTextured` y `MI_Road_Carla`,
`MI_Sidewalk_Carla` y `MI_Grass_Carla`. Ver «Assets de CARLA» en el README.
```

## Convenio de puntos

Calles, manzanas, parcelas y edificios son puntos que se leen como cajas: el transform lleva la posición, el
giro y el tamaño (como escala), y las bounds son un cubo de 1 m. Así, un *Static Mesh Spawner* con
`/Engine/BasicShapes/Cube` dibuja cada punto a su tamaño real, y *Self Pruning* ve las cajas reales. Los
puntos de mobiliario tienen escala 1, para que las mallas conserven su tamaño.

## Nodos C++ propios

| Nodo | Entradas | Salidas | Atributos | Parámetros conectados |
| --- | --- | --- | --- | --- |
| City Street Grid | — | `Roads`, `Blocks`, `UrbanBlocks`, `ParkBlocks` | Roads: `RoadKind`, `Axis`, `Col`, `Row`. Manzanas: `BlockID`, `Col`, `Row`, `Park` | `CitySize`, `BlockSize`, `ParkRatio` |
| City Lots | `Blocks` | `Lots` | `BlockID`, `Side`, `Zone`, `$Density` | `BuildingDensity`, `ZoneRadius`, `ZoneTransition`, `CenterDensityFactor` ← `ZoneCenterDensity`, `PeripheryDensityFactor` ← `ZonePeripheryDensity` |
| City Buildings | `Lots` | `Buildings` | `Height`, `Floors`, `Zone` | `BuildingHeight`, `BuildingVariation`, `ZoneRadius`, `ZoneTransition`, `CenterHeightFactor` ← `ZoneCenterHeight`, `PeripheryHeightFactor` ← `ZonePeripheryHeight` |
| City Sidewalk Points | `Blocks` | `Points` | `BlockID`, `Side` | — |
| City Crosswalks | `Roads` | `Crosswalks` | `Axis` | `AtCrossings` ← `CrosswalksAtCrossings`, `MinSpacing` ← `CrosswalkMinSpacing`, `CrosswalkWidth` |
| City Traffic Signs | `Roads`, `Blocks` | `CrosswalkSigns`, `YieldSigns`, `TrafficLights` | `Axis` | `CrosswalkSigns`, `YieldSigns`, `TrafficLights`, `TrafficLightRadius`, `AtCrossings` ← `CrosswalksAtCrossings`, `MinSpacing` ← `CrosswalkMinSpacing`, `CrosswalkWidth` |
| City Park | `Blocks` | `Lawns`, `Plants` | Plants: `BlockID` | `TreeDensity` ← `ParkTreeDensity`, `ScaleVariation` ← `ParkTreeScaleVariation` |

Los parámetros se conectan a las propiedades del mismo nombre (pines de override de PCG). Las demás
propiedades de cada nodo son constantes que se pueden cambiar en *Details*.

## Subgrafos

Todos los subgrafos empiezan igual: dos *Get Graph Parameter* (`CitySize`, `BlockSize`) conectados a un
*City Street Grid*. Los que usan `UrbanBlocks` o `ParkBlocks` le conectan también `ParkRatio`. Cada subgrafo
vuelve a calcular la retícula a partir de los parámetros: no recibe datos de otros subgrafos, así que se
puede quitar o añadir uno sin tocar los demás.

*City Street Grid* decide qué manzanas son parque con un número aleatorio por manzana, calculado a partir de
la seed y de su posición. Por eso todos los subgrafos coinciden. (No cambies la *Seed* propia de estos
nodos en *Details*: tiene que ser la misma en todos.)

### SG_Streets
`City Street Grid.Roads` → *Static Mesh Spawner* (Cube, `MI_Road`, o `MI_Road_Carla` si están las texturas
de CARLA).

### SG_Crosswalks
Parámetros extra: `CrosswalksAtCrossings` (1 o 0), `CrosswalkMinSpacing` y `CrosswalkWidth`.

`City Street Grid.Roads` → **City Crosswalks** → *Static Mesh Spawner* (Cube, `MI_Crosswalk`).

*City Crosswalks* se salta los cruces (cajas cuadradas) y, en cada calle, pide a
`CityStreetRules::CrosswalkCenters` dónde van los pasos: uno en cada extremo, a 50 cm del cruce (si
`AtCrossings` vale 1), y `Floor(largo / CrosswalkMinSpacing) − 1` repartidos por el medio. Cada paso son
franjas de 0.5 m, separadas 0.5 m, a lo ancho de la calzada (a 0.5 m de cada bordillo) y de
`CrosswalkWidth` de largo en el sentido de la circulación, pintadas 1 cm por encima de la calzada.

### SG_TrafficSigns
Parámetros extra: `CrosswalkSigns`, `YieldSigns` y `TrafficLights` (1 o 0), `TrafficLightRadius` (m), y
los tres de los pasos de peatones
(`CrosswalksAtCrossings`, `CrosswalkMinSpacing`, `CrosswalkWidth`), para que las señales coincidan con las
franjas.

`City Street Grid.Roads` y `City Street Grid.Blocks` → **City Traffic Signs** →
`CrosswalkSigns` → *Static Mesh Spawner* (`SM_SignCrosswalk`), `YieldSigns` → *Static Mesh Spawner*
(`SM_SignYield`) y `TrafficLights` → *Static Mesh Spawner* (`SM_TrafficLight`).

*City Traffic Signs* se salta los cruces y recorre cada calle en los dos sentidos. Se circula por la
derecha: las señales de cada sentido van en la acera de la derecha (la manzana de ese lado; en el borde de
la ciudad no hay, y ese lado se queda sin señales), a `CurbOffset` 0.3 m del bordillo y giradas hacia los
conductores. `CityStreetRules::StreetSigns` decide dónde:

- **Paso de peatones** (`CrosswalkSigns`): `Setback` (0.5 m) antes de cada paso de
  `CityStreetRules::CrosswalkCenters`. El paso del principio de la calle no lleva: los coches acaban de
  salir del cruce.
- **Cómo se regula cada cruce.** Para cada sentido, el nodo mira el cruce al que llega la calle:
  - A menos de `TrafficLightRadius` del centro (y con `TrafficLights` a 1): **semáforo**, en todas las
    calles que llegan a él.
  - Si no: **ceda el paso** (`YieldSigns`) en las calles del eje `YieldAxis` (1 = norte-sur); las del otro
    eje tienen prioridad.

  El semáforo o la señal de ceda el paso van `Setback` antes del paso de peatones del final de la calle (la
  línea de detención), o antes del cruce si no hay paso. Ese paso ya no lleva señal de paso de peatones.
- **Mobiliario.** El nodo calcula las farolas y los árboles de esa acera con
  `CityStreetRules::FurniturePositions` (la misma función que *City Sidewalk Points*, con `Spacing` 24 m,
  `CornerClearance` 6 m y `Phase` 0 y 0.5, que pone `BuildGraphs`). Si una señal queda a menos de
  `FurnitureClearance` (1.5 m) de alguno, retrocede hasta quedar libre. Si acabara a menos de 1 m del
  principio de la calle, se quita.

Las mallas son un poste de 2.5 m con la placa delante, mirando a +X: un cuadrado azul de 60 cm con un
triángulo blanco (paso de peatones) y un triángulo rojo de 70 cm con la punta hacia abajo y el interior
blanco (ceda el paso). El semáforo es un poste de 3.2 m con una caja negra de 1 m y tres luces
redondas (roja, ámbar y verde) que miran a +X.

### SG_Blocks
`City Street Grid.Blocks` → *Static Mesh Spawner* (Cube, `MI_Sidewalk` o `MI_Sidewalk_Carla`). Cada manzana es una losa de
15 cm sobre la calzada: la acera.

### SG_Buildings
Parámetros extra: `ParkRatio`, `BuildingDensity`, `BuildingHeight`, `BuildingVariation` y los seis de la
zonificación (`ZoneRadius`, `ZoneTransition`, `ZoneCenterHeight`, `ZonePeripheryHeight`,
`ZoneCenterDensity`, `ZonePeripheryDensity`).

**Zonificación.** Para cada parcela, `Zone = 1 − SmoothStep(R − W/2, R + W/2, d)`, donde `d` es la distancia
al centro de la ciudad, `R = ZoneRadius` y `W = 2 · ZoneTransition · R`. Vale 1 en el centro y 0 en la
periferia; con `ZoneTransition` 0 el cambio es de golpe. *City Lots* y *City Buildings* lo calculan igual y
lo guardan en el atributo `Zone`.

1. `City Street Grid.UrbanBlocks` → **City Lots** (los parques no se edifican). Dentro del anillo de acera
   (3 m), una franja de 18 m de fondo a lo largo de los cuatro lados se corta en parcelas de unos 15 m de
   frente. Las esquinas son de las filas norte y sur, así que no hay solapes. La densidad de la zona es
   `D = BuildingDensity · Lerp(ZonePeripheryDensity, ZoneCenterDensity, Zone)`, y cada parcela recibe
   `$Density = 1 − 0.5 · R / D`, con `R` aleatorio en [0, 1) a partir de la seed.
2. **Density Filter** (0.5 – 1): deja pasar las parcelas con `R ≤ D`, es decir, ese porcentaje de parcelas
   en cada zona.
3. **City Buildings**: altura `H · (1 ± 0.75 · BuildingVariation)` (mínimo 3 m), con
   `H = BuildingHeight · Lerp(ZonePeripheryHeight, ZoneCenterHeight, Zone)`; huella del
   85 % de la parcela menos hasta un 30 % · `BuildingVariation` por eje, y un desplazamiento dentro de la
   parcela que nunca la saca de ella.
4. **Transform Points**: giro aleatorio de ±4°.
5. **Self Pruning**: elimina los edificios que se solapen.
6. **Static Mesh Spawner**: Cube con `MI_Building_A`, `_B` o `_C` (elección ponderada, con la seed).

### SG_StreetLamps
`City Street Grid.Blocks` → **City Sidewalk Points** (`Spacing` 24 m, `Phase` 0, `CurbOffset` 0.6 m,
`CornerClearance` 6 m) → *Static Mesh Spawner* (`SM_StreetLamp`).

### SG_Trees
`City Street Grid.Blocks` → **City Sidewalk Points** (`Spacing` 24 m, `Phase` 0.5, `CurbOffset` 1.4 m,
`CornerClearance` 6 m) → **Transform Points** (giro 0 – 360°, escala uniforme 0.8 – 1.25) →
*Static Mesh Spawner* (`SM_Tree`). Con `Phase` 0.5 los árboles quedan a medio camino entre dos farolas.
Con CARLA, el spawner elige entre cinco árboles de CARLA (el plátano, con peso 3) y la escala pasa a
0.6 – 0.8.

### SG_Parks
Parámetros extra: `ParkRatio`, `ParkTreeDensity` y `ParkTreeScaleVariation`.

1. `City Street Grid.ParkBlocks` → **City Park**.
2. `Lawns` → *Static Mesh Spawner* (Cube, `MI_Grass`): el césped, 10 cm por encima de la acera, dentro del
   anillo de acera.
3. `Plants` (un hueco cada 6 m, desplazado hasta un 35 %, con probabilidad `ParkTreeDensity` y escala
   `1 ± 0.5 · ParkTreeScaleVariation`) → **Transform Points** (giro 0 – 360°) → *Static Mesh Spawner*
   (`SM_Tree` con peso 2 y `SM_Bush` con peso 1). Con CARLA, el césped es `MI_Grass_Carla`, los árboles son
   nueve especies de CARLA (mismo peso total que antes frente a `SM_Bush`) y *Transform Points* añade una
   escala de 0.5 – 0.65.

## PCG_City

- *Graph Parameters*: `CitySize`, `BlockSize`, `BuildingDensity`, `BuildingHeight`, `BuildingVariation`,
  `ParkRatio`, `ParkTreeDensity`, `ParkTreeScaleVariation`, los seis `Zone*`, `CrosswalksAtCrossings`,
  `CrosswalkMinSpacing`, `CrosswalkWidth`, `CrosswalkSigns`, `YieldSigns`, `TrafficLights`,
  `TrafficLightRadius` (Double; el panel los escribe,
  con los factores a 1 si la zonificación está desactivada), y `GraphVersion`
  (la versión del código que montó los grafos) y `CarlaAssets` (qué assets de CARLA usan; si cambia,
  se rehacen).
- Un *Get Graph Parameter* por parámetro y un nodo *Subgraph* por sistema. Cada nodo *Subgraph* recibe por
  sus pines de parámetro los *Graph Parameters* que tiene su subgrafo (lista `Systems` en `BuildGraphs`).

## Añadir un tipo de mobiliario

1. En `BuildGraphs`, copia el bloque de `SG_Trees` con otro nombre (por ejemplo, `SG_Benches`) y otra malla.
2. Elige un `Phase` libre (0.25 o 0.75) para que no coincida con las farolas ni con los árboles.
3. Añade el subgrafo a `Systems` (con los parámetros que recibe) en el bloque de `PCG_City` y a `SubgraphNames`.
4. Sube `FCityContent::GraphVersion`. En la siguiente generación, los grafos se rehacen solos.
