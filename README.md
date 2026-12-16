# GK1_p3 – Obrót obrazu na krzywej Béziera

## Uruchomienie

Wymagania: CMake ≥ 3.16, kompilator C++17, Qt 6 (Widgets).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/p3
```

Jeśli CMake nie znajduje Qt: `-DCMAKE_PREFIX_PATH=/opt/homebrew/opt/qt` (macOS). Program uruchamiamy z katalogu projektu (dialogi otwierają się w `data/`).

## Obsługa

- **Generate** – losuje N punktów kontrolnych (krzywa stopnia N−1). Punkty przeciąga się myszą, także w trakcie animacji.
- **Visible polyline** – pokazuje/ukrywa łamaną kontrolną i punkty.
- **Load / Save** – łamana w pliku tekstowym, jeden punkt `x y` na wiersz.
- **Image → Load** – wczytanie obrazu (większe niż 300 px są zmniejszane). **Gray colors** – odcienie szarości.
- **Rotating** – obrót naiwny albo z filtrowaniem.
- **Animation** – *Moving on the curve*: obraz jedzie po krzywej, obrócony stycznie; *Rotation*: obraz stoi i obraca się wokół środka. **Start / Stop**.

## Jak to działa

| Etap | Plik | Opis |
|---|---|---|
| Krzywa | `model/BezierCurve.cpp` | `B(t) = Σ C(n,i) tⁱ(1−t)ⁿ⁻ⁱ Pᵢ`, styczna `B'(t) = n Σ C(n−1,i) tⁱ(1−t)ⁿ⁻¹⁻ⁱ (Pᵢ₊₁−Pᵢ)` |
| Ruch | `ui/CanvasWidget.cpp` | `QTimer` 16 ms; krok `Δt = v / |B'(t)|` → stała prędkość w pikselach; na końcach krzywej zawraca |
| Kąt | `ui/CanvasWidget.cpp` | `atan2(B'y, B'x)` + obrót własny w trybie *Rotation* |
| Obrót naiwny | `render/Rotation.cpp` | dla każdego piksela wyniku obrót odwrotny i najbliższy piksel źródła |
| Obrót z filtrowaniem | `render/Rotation.cpp` | kąt = k·90° + r, r ∈ [−45°, 45°]; k obrotów o 90° (bezstratnie), potem `ShearX(−tg r/2) · ShearY(sin r) · ShearX(−tg r/2)`; w każdym shearze przesunięcie wiersza/kolumny jest stałe, więc piksel to interpolacja liniowa dwóch sąsiadów |
