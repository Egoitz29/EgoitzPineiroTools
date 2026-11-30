# EgoitzPineiroTools · Generador procedural de ciudades

Plugin de Unreal Engine 5.8 que genera ciudades pequeñas con el PCG Framework: red de calles, manzanas
con acera, pasos de peatones, señales de tráfico, semáforos, edificios, parques, farolas y árboles. Los ingenieros de escenarios lo manejan desde un panel propio del
editor, sin abrir ningún grafo. Con la misma seed y los mismos parámetros sale siempre la misma ciudad.

## Instalación

1. Copia la carpeta `EgoitzPineiroTools` en `<TuProyecto>/Plugins/`. El proyecto tiene que ser de C++.
2. Haz clic derecho en el `.uproject` y elige *Generate Visual Studio project files*.
3. Compila el proyecto en *Development Editor* y ábrelo.
4. En *Edit › Plugins*, comprueba que **EgoitzPineiroTools - City Generator** está activado.

El plugin **PCG** se activa solo, porque está declarado como dependencia en el `.uplugin`. No hay que tocar
nada del proyecto anfitrión: el código, los grafos, los materiales y las mallas están dentro del plugin.

## Uso

1. Abre el panel con el botón **Ciudad** de la barra de herramientas (junto a *Play*) o desde
   *Tools › Generador de ciudades*.
2. Ajusta los parámetros y pulsa **Generar ciudad**. La ciudad aparece centrada en el origen del nivel,
   dentro de un actor `ProceduralCity`.
   - La primera vez, el botón crea también el contenido del plugin en `Content/CityGenerator`
     (materiales, mallas y grafos). No hace falta ningún paso manual.
3. **Limpiar ciudad** elimina por completo la ciudad: el actor y todo lo que PCG generó dentro de él.
   *Generar ciudad* también limpia la ciudad anterior antes de crear la nueva.
4. Con **Regenerar al cambiar un valor** activado, la ciudad se actualiza al soltar un deslizador o al
   escribir un valor.
5. **Aleatoria** elige una seed nueva al azar.

Bajo los botones aparecen los mensajes (avisos y errores), que se pueden seleccionar y copiar con
**Copiar mensajes**. La sección **Ciudad en el nivel** cuenta las instancias de cada tipo
(malla / material) y muestra una **huella**: un número que resume la posición, el giro y la escala de
todas las instancias. Dos ciudades con la misma huella son la misma ciudad.

**Reproducir un escenario:** basta con guardar la seed y los cinco parámetros.

## Parámetros

| Panel | Graph Parameter | Rango | Qué controla |
| --- | --- | --- | --- |
| Tamaño de la ciudad (m) | `CitySize` | 50 – 3000 | Lado de la ciudad cuadrada. Manzanas por lado = Floor((CitySize − 8) / (BlockSize + 8)). |
| Tamaño de manzana (m) | `BlockSize` | 15 – 300 | Lado de cada manzana, acera incluida. Con manzanas pequeñas hay más cruces. El panel muestra cuántas manzanas y cruces salen. |
| Densidad (0-1) | `BuildingDensity` | 0 – 1 | Parte de las parcelas que se construyen: 0 es una zona abierta y 1, un cañón urbano. |
| Altura media (m) | `BuildingHeight` | 3 – 300 | Altura media de los edificios. |
| Variación (0-1) | `BuildingVariation` | 0 – 1 | Diferencia entre edificios: altura ±75 %, huella entre el 85 % y el 55 % de la parcela y desplazamiento dentro de ella. Con 0, todos iguales. |
| Centro y periferia | — | sí / no | Activa la zonificación. Desactivada, el panel pone a 1 los cuatro factores de zona. |
| Radio del centro (m) | `ZoneRadius` | 10 – 3000 | Distancia desde el centro de la ciudad hasta donde empieza la periferia. |
| Transición (0-1) | `ZoneTransition` | 0 – 1 | 0: el centro acaba de golpe en el radio. 1: cambio gradual desde el centro hasta el doble del radio. |
| Altura en el centro / en la periferia (x) | `ZoneCenterHeight`, `ZonePeripheryHeight` | 0.1 – 5 | Multiplican la altura media en cada zona. |
| Densidad en el centro / en la periferia (x) | `ZoneCenterDensity`, `ZonePeripheryDensity` | 0 – 2 | Multiplican la densidad en cada zona (como mucho, todas las parcelas). |
| Pasos en los cruces | `CrosswalksAtCrossings` | sí / no | Un paso de peatones en cada brazo de cada cruce, junto al cruce. |
| Distancia mínima en calles largas (m) | `CrosswalkMinSpacing` | 20 – 1000 | Las calles largas tienen pasos intermedios: tantos como quepan a esta distancia como mínimo (Floor(largo / distancia) − 1). |
| Ancho del paso (m) | `CrosswalkWidth` | 2 – 8 | Largo de las franjas del paso, en el sentido de la circulación. |
| Señales: paso de peatones | `CrosswalkSigns` | sí / no | Una señal de paso de peatones en la acera, antes de cada paso al que llegan los coches. |
| Señales: ceda el paso en los cruces | `YieldSigns` | sí / no | Una señal de ceda el paso antes de cada cruce sin semáforo en las calles norte-sur (eje Y). Las calles este-oeste tienen prioridad. |
| Semáforos en el centro | `TrafficLights` | sí / no | Un semáforo en cada llegada de los cruces cercanos al centro. Esos cruces no llevan ceda el paso. |
| Radio con semáforos (m) | `TrafficLightRadius` | 0 – 3000 | Los cruces a menos de esta distancia del centro tienen semáforos. Con 3000, todos. |
| Manzanas que son parque (0-1) | `ParkRatio` | 0 – 1 | Parte de las manzanas que son parque en lugar de edificarse. |
| Densidad de árboles (0-1) | `ParkTreeDensity` | 0 – 1 | Parte de los huecos del parque (uno cada 6 m) que tienen un árbol o un arbusto. |
| Variación de escala (0-1) | `ParkTreeScaleVariation` | 0 – 1 | Diferencia de tamaño de la vegetación de los parques: con 1, de la mitad a una vez y media. |
| Seed | *Seed* del PCG Component | 0 – 9 999 999 | Identifica el escenario. Cambia qué manzanas son parque, qué parcelas se construyen, la forma, la posición, el giro y el color de los edificios, y la vegetación. |

Constantes, en las propiedades de cada nodo (en metros): calle 8, acera 3, bordillo 0.15, fondo de
parcela 18, frente de parcela ≈ 15, farolas cada 24 y árboles cada 24 (desfasados 12), a 6 de las esquinas.

## Cómo funciona

```
PCG_City ── pasa los parámetros a cada subgrafo ──┬─► SG_Streets      calzada
                                                   ├─► SG_Crosswalks   pasos de peatones
                                                   ├─► SG_TrafficSigns señales de tráfico
                                                   ├─► SG_Blocks       manzanas (acera)
                                                   ├─► SG_Buildings    edificios
                                                   ├─► SG_StreetLamps  farolas
                                                   ├─► SG_Trees        árboles de las aceras
                                                   └─► SG_Parks        césped, árboles y arbustos

Cada subgrafo empieza igual:  CitySize, BlockSize (y ParkRatio) ─► City Street Grid ─► Roads / Blocks / UrbanBlocks / ParkBlocks

SG_Crosswalks: Roads ─► City Crosswalks ─► Static Mesh Spawner
SG_TrafficSigns: Roads + Blocks ─► City Traffic Signs ─┬─► CrosswalkSigns ─► Static Mesh Spawner (paso de peatones)
                                                       ├─► YieldSigns     ─► Static Mesh Spawner (ceda el paso)
                                                       └─► TrafficLights  ─► Static Mesh Spawner (semáforo)
SG_Buildings:  UrbanBlocks ─► City Lots ─► Density Filter ─► City Buildings ─► Transform Points ─► Self Pruning ─► Static Mesh Spawner
SG_Trees:      Blocks ─► City Sidewalk Points ─► Transform Points ─► Static Mesh Spawner
SG_Parks:      ParkBlocks ─► City Park ─┬─► Lawns ─► Static Mesh Spawner (césped)
                                        └─► Plants ─► Transform Points ─► Static Mesh Spawner (árbol o arbusto)
```

- **Calles y manzanas.** *City Street Grid* calcula una retícula de cruces centrada en el origen
  (`FCityGrid`). Saca dos conjuntos de puntos: `Roads` (un cruce en cada nudo y una calle entre cada dos
  cruces, sin solapes) y `Blocks` (el hueco entre cuatro cruces). Las manzanas salen de las calles, así que
  nunca las invaden. Con la seed decide además qué manzanas son parque (`ParkRatio`) y las separa en
  `UrbanBlocks` y `ParkBlocks`. Como la decisión depende solo de la seed y de la posición de la manzana,
  todos los subgrafos coinciden en cuáles son.
- **Edificios.** Solo en las `UrbanBlocks`. *City Lots* reparte el borde interior de cada manzana (dentro de la acera) en parcelas
  que dan a la calle, y le pone a cada una un `$Density` con la seed. Un *Density Filter* estándar
  (0.5 – 1) deja pasar el porcentaje `BuildingDensity`. *City Buildings* calcula la altura, la huella y la
  posición de cada edificio dentro de su parcela. *Transform Points* le da unos grados de giro,
  *Self Pruning* elimina cualquier solape y *Static Mesh Spawner* elige uno de tres materiales.
- **Pasos de peatones.** *City Crosswalks* recorre las calles de `Roads` (no los cruces) y pinta pasos de
  cebra: uno en cada extremo de la calle, a 50 cm del cruce, y más en medio de las calles largas, nunca a
  menos de `CrosswalkMinSpacing` entre ellos. Dónde van lo decide `CityStreetRules::CrosswalkCenters`, la
  misma función que usarán los sistemas que tengan que respetarlos.
- **Señales de tráfico.** *City Traffic Signs* recorre cada calle en los dos sentidos (se circula por la
  derecha) y pone las señales en la acera de la derecha del carril, a 0.3 m del bordillo y mirando a los
  conductores: una de **paso de peatones** antes de cada paso al que llegan los coches y una de **ceda el
  paso** antes de cada cruce en las calles norte-sur, que ceden a las este-oeste. La de ceda el paso va antes
  del paso de peatones del cruce, si lo hay, y entonces ese paso no lleva otra señal. Cada señal queda a
  0.5 m de lo que anuncia y, si cae a menos de 1.5 m de una farola o de un árbol, retrocede hasta quedar
  libre. Las reglas están en `CityStreetRules::StreetSigns`, que usa los mismos pasos de peatones
  (`CrosswalkCenters`) y el mismo mobiliario (`FurniturePositions`) que los otros subgrafos. En el borde
  de la ciudad no hay acera exterior, así que ese lado no lleva señales.
- **Semáforos.** Los cruces a menos de `TrafficLightRadius` del centro de la ciudad están regulados: cada
  calle que llega a ellos, en los dos ejes, tiene un semáforo en la línea de detención (antes del paso de
  peatones del cruce), en la acera de la derecha y mirando a los conductores. Esos cruces no llevan ceda el
  paso, y su paso de peatones no lleva señal propia. Así el centro queda regulado por semáforos y la
  periferia por prioridad y ceda el paso. Lo decide el mismo nodo, *City Traffic Signs*, con las mismas
  reglas de colocación que las señales.
- **Zonificación.** *City Lots* y *City Buildings* calculan para cada parcela un gradiente `Zone`: 1 en el
  centro de la ciudad y 0 en la periferia, con un paso suave alrededor de `ZoneRadius` cuya anchura marca
  `ZoneTransition`. Lo guardan como atributo y lo usan para interpolar entre los factores de la periferia y
  los del centro: la densidad en *City Lots* y la altura en *City Buildings*. Así sale un centro denso y
  alto y una periferia baja y dispersa.
- **Parques.** *City Park* cubre cada `ParkBlock` de césped y prepara un hueco cada 6 m, algo desplazado.
  Cada hueco tiene planta con probabilidad `ParkTreeDensity` y un tamaño que varía según
  `ParkTreeScaleVariation`. *Transform Points* gira cada planta y el *Static Mesh Spawner* elige entre árbol
  y arbusto (dos árboles por cada arbusto), siempre con la seed.
- **Mobiliario.** *City Sidewalk Points* pone puntos a lo largo de las aceras, mirando a la calle y a
  6 m de las esquinas, para que nunca caigan en un cruce. Las farolas van cerca del bordillo y los
  árboles, a medio camino entre farola y farola (`Phase` 0.5), con giro y tamaño aleatorios.
- **Integración con el panel.** El panel escribe los valores en los *Graph Parameters* de `PCG_City`
  (`SetGraphParameter`) y la seed en el PCG Component, y llama a `GenerateLocal`. `PCG_City` pasa los
  parámetros a cada subgrafo por los pines de parámetro del nodo *Subgraph*.

Cada sistema está en su propio subgrafo y solo depende de los parámetros: añadir uno nuevo no cambia
los demás. El detalle nodo a nodo está en [`Docs/Grafos.md`](Docs/Grafos.md).

### Determinismo

Fuera de PCG no hay azar. Cada punto tiene un `$Seed` calculado a partir de su posición, y todos los nodos
aleatorios (*City Street Grid*, *City Lots*, *City Buildings*, *City Park*, *Transform Points*, *Self Pruning* y
*Static Mesh Spawner*) lo
combinan con la seed del PCG Component. Con la misma seed, cada parcela saca siempre los mismos números; con
otra seed, las reglas son las mismas pero los valores cambian.

### Limpieza

Todo lo que genera la herramienta vive dentro de un actor con el tag `EPT_CityGenerated`. Limpiar llama a
`CleanupLocal` en su PCG Component y después destruye el actor.

### Contenido generado por código

`Content/CityGenerator` no se edita a mano. Lo crea `FCityContent` la primera vez que se genera una ciudad:

- Materiales (`M_CityColor` y sus instancias) y mallas (`SM_StreetLamp`, `SM_Tree`, `SM_Bush`,
  `SM_SignCrosswalk`, `SM_SignYield`, `SM_TrafficLight`): se crean si faltan.
- Grafos (`PCG_City` y `Subgraphs/SG_*`): llevan la versión del código que los montó, en el parámetro
  `GraphVersion` de `PCG_City`. Si falta un grafo o la versión no coincide, se vuelven a montar todos.
  **Rehacer grafos**, en el panel, los vuelve a montar a la fuerza.

## Estructura del plugin

```
EgoitzPineiroTools/
├── EgoitzPineiroTools.uplugin
├── Resources/Icon128.png
├── Docs/Grafos.md                          los grafos nodo a nodo
└── Source/
    ├── EgoitzPineiroToolsRuntime/          Runtime: nodos PCG y actor de la ciudad
    │   ├── Public/CityGrid.h               la retícula de calles (única fuente de verdad)
    │   ├── Public/CityStreetRules.h        qué va dónde a lo largo de una calle (pasos, mobiliario, señales)
    │   ├── Public/ProceduralCityActor.h    el actor que contiene la ciudad
    │   └── Public/CityPCG/                 un nodo por archivo y los nombres de pines y atributos
    └── EgoitzPineiroToolsEditor/           Editor: panel, menú, botón y contenido
        └── Private/
            ├── SCityPanel                  la interfaz Slate
            ├── CityGenerator               generar, limpiar y estadísticas (sin interfaz)
            ├── CityContent                 crea los materiales, las mallas y los grafos
            └── CityParams.h                los seis parámetros y sus nombres en los grafos
```

Los nodos están en un módulo **Runtime** para que existan también en una build empaquetada. El panel está en
un módulo **Editor**, que nunca llega a la build final.

### Assets de CARLA (opcionales)

Si el proyecto tiene el contenido de [CARLA](https://carla.org) en `Content/Carla`, el generador lo usa; si
no, sigue con sus propias mallas y colores. Cada asset se comprueba por separado:

- **Calzada, acera y césped:** las texturas `Asphalt1_Diff/Norm`, `T_SideWalk_d` y `Grass1_Diff/Norm`, en
  `MI_Road_Carla`, `MI_Sidewalk_Carla` y `MI_Grass_Carla`. Estas instancias son de `M_CityTextured`, que
  repite la textura según la posición en el mundo (cada 4, 2 y 3 m). Así no se estira en las cajas
  escaladas de calles y manzanas, como pasaría con los materiales originales de CARLA.
- **Árboles de las aceras:** plátano (peso 3), arce, roble, nogal y sasafrás de
  `Vegetation/00_LegacyAssets/Trees`, a escala 0.6 – 0.8 para que la copa quepa sobre la acera.
- **Árboles de los parques:** nueve especies de la misma carpeta, a escala 0.5 – 0.65, y `SM_Bush` en
  la misma proporción que antes (dos árboles por arbusto).

Solo se usan los árboles de `00_LegacyAssets`, que son ligeros (de 800 a 15 000 triángulos). Los de
`Vegetation/Trees` tienen entre 130 000 y 3,2 millones de triángulos y serían demasiado pesados para una
ciudad entera. `PCG_City` guarda qué assets de CARLA usó (`CarlaAssets`): si se añaden o se quitan,
la siguiente generación rehace los grafos.

Los assets de CARLA son © CARLA Team (Computer Vision Center, UAB) y tienen licencia
[Creative Commons Attribution 4.0](http://creativecommons.org/licenses/by/4.0/). No están dentro del plugin.

## Ampliar

- **Un tipo de mobiliario nuevo** (bancos, papeleras…): copia la parte de `SG_Trees` en
  `CityContent.cpp › BuildGraphs`. Usa otro `Phase` (por ejemplo, 0.25) para que no coincida con farolas ni
  árboles, añade el subgrafo a la lista `Systems` de `PCG_City` y sube `FCityContent::GraphVersion`. Los
  sistemas que ya existen no cambian.
- **Otros edificios:** añade entradas al *Static Mesh Spawner* de `SG_Buildings`.
- **Otra capa:** escribe un nodo nuevo partiendo de cualquiera de `Source/EgoitzPineiroToolsRuntime/Public/CityPCG`.
  Las utilidades de `CityPCGUtils.h` leen y crean puntos con el mismo convenio de cajas.

Cuando cambies cómo se montan los grafos, sube `FCityContent::GraphVersion`: la siguiente generación los
rehará sola en todos los proyectos.

## Demostración

1. **Generación completa:** pulsa *Generar ciudad* con los valores por defecto.
2. **Misma seed, mismo resultado:** anota la huella, pulsa *Limpiar ciudad* y luego *Generar ciudad*. Sale la
   misma huella.
3. **Otra seed, otra ciudad:** pulsa *Aleatoria* y *Generar ciudad*. Cambian los edificios, los colores y los
   árboles, y también la huella; las reglas son las mismas.
4. **Efecto de los parámetros:** activa *Regenerar al cambiar un valor* y mueve cada deslizador.

## Limitaciones conocidas

- La ciudad es una retícula regular, centrada en el origen del mundo. Mover el actor no mueve la ciudad.
- La generación se hace en el editor; la ciudad generada se guarda con el nivel.
