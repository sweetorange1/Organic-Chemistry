#include "MoleculeCanvas.h"

#include <cmath>

namespace organic
{

namespace
{
// Light clinical palette
const juce::Colour kBondHeavy    { 0xFF5A5A56 };
const juce::Colour kBondHydrogen { 0xFFC8C8C2 };
const juce::Colour kHintText     { 0xFFAAAAA4 };
const juce::Colour kFormulaText  { 0xFF6E6E68 };

// Pixel margin around the molecule when fitting it into the canvas.
constexpr float kFitPadding = 24.0f;
}

MoleculeCanvas::MoleculeCanvas()
{
    setName ("Molecule canvas");
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::NormalCursor);
}

void MoleculeCanvas::resized()
{
    // Layout is derived from bounds at paint time; the auto-fit scale settles
    // on its own over the next few frames.
}

juce::Point<float> MoleculeCanvas::canvasCentre() const
{
    return getLocalBounds().toFloat().getCentre();
}

// ---------------------------------------------------------------------------
//  Coordinate transforms
// ---------------------------------------------------------------------------

juce::Point<float> MoleculeCanvas::modelToScreen (juce::Point<float> p) const
{
    return canvasCentre() + (p - modelCentre) * drawScale();
}

juce::Point<float> MoleculeCanvas::modelToVisualScreen (juce::Point<float> p) const
{
    return canvasCentre() + (p - modelCentre) * (drawScale() * visualBreathScale());
}

juce::Point<float> MoleculeCanvas::screenToModel (juce::Point<float> p) const
{
    const float s = drawScale();
    if (s < 0.0001f)
        return modelCentre;

    return modelCentre + (p - canvasCentre()) / s;
}

// ---------------------------------------------------------------------------
//  Auto-fit  (problem 3: molecule grows -> view scales down)
// ---------------------------------------------------------------------------

void MoleculeCanvas::updateViewScale (float dt)
{
    const auto area = getLocalBounds().toFloat();

    // Usable drawing area: the full canvas with a small margin on each side.
    const float usableW = juce::jmax (1.0f, area.getWidth()  - kFitPadding * 2.0f * uiScale);
    const float usableH = juce::jmax (1.0f, area.getHeight() - kFitPadding * 2.0f * uiScale);

    if (molecule.atoms().empty())
    {
        viewScaleTarget = 1.0f;
        modelCentre = { 0.0f, 0.0f };
    }
    else
    {
        const auto box = molecule.boundingBox();

        // Track the molecule's centre so it stays visually centred.
        modelCentre = box.getCentre();

        // Fit the box into the rectangular canvas. Never scale above 1.0, so
        // small molecules keep their natural size.
        if ((box.getWidth() > 1.0f || box.getHeight() > 1.0f) && uiScale > 0.0001f)
        {
            // usable is already in screen px, so divide out uiScale to get the
            // pure view component of the transform.
            const float fitW = (usableW / uiScale) / box.getWidth();
            const float fitH = (usableH / uiScale) / box.getHeight();
            viewScaleTarget = juce::jlimit (0.22f, 1.0f, juce::jmin (fitW, fitH));
        }
        else
        {
            viewScaleTarget = 1.0f;
        }
    }

    // Ease towards the target so growth never snaps.
    viewScale += (viewScaleTarget - viewScale) * juce::jmin (1.0f, dt * 0.07f);
}

// ---------------------------------------------------------------------------
//  Painting
// ---------------------------------------------------------------------------

void MoleculeCanvas::paint (juce::Graphics& g)
{
    if (molecule.atoms().empty())
    {
        paintEmptyHint (g);
        paintGhost (g);
        return;
    }

    paintAudioHalo (g);
    paintHalogenAuras (g);
    paintBonds (g);
    paintAtoms (g);
    paintStructuralFormula (g);
    paintGhost (g);

    if (rippleAnim < 1.0f)
    {
        const float t = rippleAnim;
        const float r = (8.0f + t * 34.0f) * uiScale;
        const float alpha = (1.0f - t) * 0.30f;

        g.setColour (juce::Colour (elementInfo (currentElement).colour).withAlpha (alpha));
        g.drawEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (ripplePos),
                       1.2f * uiScale);
    }

    // 右上角波形预览窗口已移至 PluginEditor（标题带右上角），不再在画布内绘制。
}

void MoleculeCanvas::paintAudioHalo (juce::Graphics& g) const
{
    if (audioPulse <= 0.01f)
        return;

    // 淡雅谐波微光：若有卤素取代基，向该卤素色轻微偏移；否则使用 CPK 氮蓝。
    juce::Colour haloColour (0xFF4A7BC4);
    for (const auto& atom : molecule.atoms())
    {
        if (isHalogen (atom.element))
        {
            haloColour = juce::Colour (elementInfo (atom.element).colour);
            break;
        }
    }

    const auto centre = canvasCentre();
    const float radius = (135.0f + audioPulse * 48.0f) * drawScale();
    const float alpha = juce::jlimit (0.0f, 0.14f, audioPulse * 0.13f);

    juce::ColourGradient grad (haloColour.withAlpha (alpha), centre.x, centre.y,
                               haloColour.withAlpha (0.0f), centre.x + radius, centre.y, true);
    g.setGradientFill (grad);
    g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre));
}

void MoleculeCanvas::paintHalogenAuras (juce::Graphics& g) const
{
    const auto& atoms = molecule.atoms();
    const float s = drawScale() * visualBreathScale();
    const float pulse = audioPulse;

    for (size_t i = 0; i < atoms.size(); ++i)
    {
        const auto& a = atoms[i];
        if (! isHalogen (a.element) || a.spawnAnim < 0.02f)
            continue;

        const auto colour = juce::Colour (elementInfo (a.element).colour);
        const auto centre = modelToVisualScreen (a.pos);
        const float alphaScale = a.spawnAnim;
        const float phaseOffset = static_cast<float> (i) * 0.31f;

        if (a.element == Element::Fluorine)
        {
            // F 氟（Comb 梳状共振）：3 圈等相位差向外扩散的同心翠绿细环
            const float basePhase = std::fmod (fxAnimTime * 1.15f + phaseOffset, 1.0f);
            for (int k = 0; k < 3; ++k)
            {
                const float u = std::fmod (basePhase + static_cast<float> (k) / 3.0f, 1.0f);
                const float r = (17.0f + u * (28.0f + pulse * 14.0f)) * s;
                const float ringAlpha = (1.0f - u) * (0.28f + pulse * 0.48f) * alphaScale;
                g.setColour (colour.withAlpha (ringAlpha));
                g.drawEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre),
                               (1.1f + pulse * 0.45f) * uiScale);
            }
        }
        else if (a.element == Element::Chlorine)
        {
            // Cl 氯（2x Ring Mod 环形调制）：绕氯原子持续旋转的精致虚线干涉环
            const float r = (22.5f + pulse * 9.5f) * s;
            const float rot = fxAnimTime * (1.85f + pulse * 1.15f) + phaseOffset * 6.283185f;
            const float ringAlpha = (0.32f + pulse * 0.48f) * alphaScale;
            constexpr int segments = 10;
            const float segStep = juce::MathConstants<float>::twoPi / static_cast<float> (segments);
            const float arcLen = segStep * 0.56f;

            g.setColour (colour.withAlpha (ringAlpha));
            for (int seg = 0; seg < segments; ++seg)
            {
                const float a0 = rot + static_cast<float> (seg) * segStep;
                juce::Path arc;
                arc.addCentredArc (centre.x, centre.y, r, r, 0.0f, a0, a0 + arcLen, true);
                g.strokePath (arc, juce::PathStrokeType ((1.25f + pulse * 0.45f) * uiScale,
                                                         juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::rounded));
            }
            // 内层反向微弱谐波细环
            const float rInner = (19.0f + pulse * 4.5f) * s;
            g.setColour (colour.withAlpha ((0.14f + pulse * 0.22f) * alphaScale));
            g.drawEllipse (juce::Rectangle<float> (rInner * 2.0f, rInner * 2.0f).withCentre (centre),
                           0.85f * uiScale);
        }
        else if (a.element == Element::Bromine)
        {
            // Br 溴（ADAA Saturation 饱和失真）：温润的红棕模拟饱和径向辉光
            const float outerR = (38.0f + pulse * 20.0f) * s;
            const float coreAlpha = (0.24f + pulse * 0.32f) * alphaScale;
            juce::ColourGradient grad (colour.withAlpha (coreAlpha), centre.x, centre.y,
                                       colour.withAlpha (0.0f), centre.x + outerR, centre.y, true);
            g.setGradientFill (grad);
            g.fillEllipse (juce::Rectangle<float> (outerR * 2.0f, outerR * 2.0f).withCentre (centre));
        }
        else if (a.element == Element::Iodine)
        {
            // I 碘（3-Voice Chorus 三声部合唱）：3 个相差 120° 缓慢公转漂移的紫罗兰重影环
            const float orbit = (6.8f + pulse * 7.2f) * s;
            const float ringR = (20.0f + pulse * 2.2f) * s;
            const float ringAlpha = (0.28f + pulse * 0.36f) * alphaScale;
            const float baseAngle = fxAnimTime * 1.55f + phaseOffset * 6.283185f;
            g.setColour (colour.withAlpha (ringAlpha));
            for (int v = 0; v < 3; ++v)
            {
                const float ang = baseAngle + static_cast<float> (v) * (juce::MathConstants<float>::twoPi / 3.0f);
                const juce::Point<float> offset { std::cos (ang) * orbit, std::sin (ang) * orbit };
                g.drawEllipse (juce::Rectangle<float> (ringR * 2.0f, ringR * 2.0f).withCentre (centre + offset),
                               (1.2f + pulse * 0.35f) * uiScale);
            }
        }
    }
}

void MoleculeCanvas::paintBonds (juce::Graphics& g) const
{
    const auto& atoms = molecule.atoms();
    const float s = drawScale() * visualBreathScale();

    for (size_t bi = 0; bi < molecule.bonds().size(); ++bi)
    {
        const auto& b = molecule.bonds()[bi];
        const auto& A = atoms[(size_t) b.a];
        const auto& B = atoms[(size_t) b.b];

        const bool involvesH = A.isHydrogen || B.isHydrogen;

        const float anim = juce::jmin (A.spawnAnim, B.spawnAnim);
        if (anim < 0.02f)
            continue;

        const auto pa = modelToVisualScreen (A.pos);
        const auto pb = modelToVisualScreen (B.pos);

        auto dir = pb - pa;
        const float len = dir.getDistanceFromOrigin();
        if (len < 0.01f)
            continue;
        dir /= len;

        // Perpendicular offset direction, used to fan out multiple bond lines.
        const juce::Point<float> normal { -dir.y, dir.x };

        // Trim the line back to each atom's edge.
        const float breathA = 1.0f + audioPulse * (A.isHydrogen ? 0.035f : 0.065f);
        const float breathB = 1.0f + audioPulse * (B.isHydrogen ? 0.035f : 0.065f);
        const float rA = elementInfo (A.element).radius * s * (0.55f + 0.45f * A.spawnAnim) * breathA;
        const float rB = elementInfo (B.element).radius * s * (0.55f + 0.45f * B.spawnAnim) * breathB;

        const auto p1 = pa + dir * (rA - 1.0f * uiScale);
        const auto p2 = pb - dir * (rB - 1.0f * uiScale);

        const bool isHovered = ((int) bi == hoveredBond);
        const float hoverBoost = isHovered ? hoverAnim : 0.0f;

        auto colour = involvesH ? kBondHydrogen : kBondHeavy;
        if (hoverBoost > 0.01f)
            colour = colour.interpolatedWith (juce::Colour (0xFF2A6FB0), hoverBoost * 0.75f);

        const float baseThickness = (involvesH ? 1.0f : 1.6f) * uiScale
                                        * (1.0f + hoverBoost * 0.35f);
        const float alpha = anim * (involvesH ? 0.72f : 0.9f);

        g.setColour (colour.withAlpha (alpha));

        // Bond order rendering: 1 line, 2 parallel lines, 3 lines.
        // orderAnim eases the gap open when the order changes.
        const int order = juce::jlimit (1, 3, b.order);
        const float gap = 3.2f * s * b.orderAnim;

        if (order == 1)
        {
            g.drawLine (p1.x, p1.y, p2.x, p2.y, baseThickness);
        }
        else if (order == 2)
        {
            const auto o = normal * gap;
            g.drawLine (p1.x + o.x, p1.y + o.y, p2.x + o.x, p2.y + o.y, baseThickness * 0.85f);
            g.drawLine (p1.x - o.x, p1.y - o.y, p2.x - o.x, p2.y - o.y, baseThickness * 0.85f);
        }
        else
        {
            const auto o = normal * (gap * 1.35f);
            g.drawLine (p1.x, p1.y, p2.x, p2.y, baseThickness * 0.8f);
            g.drawLine (p1.x + o.x, p1.y + o.y, p2.x + o.x, p2.y + o.y, baseThickness * 0.7f);
            g.drawLine (p1.x - o.x, p1.y - o.y, p2.x - o.x, p2.y - o.y, baseThickness * 0.7f);
        }

        // Hovering a bond hints that it is clickable.
        if (hoverBoost > 0.01f && ! involvesH)
        {
            const int maxOrder = molecule.maxOrderForBond ((int) bi);
            if (maxOrder > 1)
            {
                const auto mid = (p1 + p2) * 0.5f;
                g.setColour (juce::Colour (0xFF2A6FB0).withAlpha (0.16f * hoverBoost));
                g.fillEllipse (juce::Rectangle<float> (13.0f * uiScale * 2.0f,
                                                       13.0f * uiScale * 2.0f).withCentre (mid));
            }
        }
    }
}

void MoleculeCanvas::paintAtoms (juce::Graphics& g) const
{
    const auto& atoms = molecule.atoms();
    const float s = drawScale() * visualBreathScale();

    // Hydrogens first so heavy atoms sit on top.
    for (int pass = 0; pass < 2; ++pass)
    {
        const bool drawHydrogen = (pass == 0);

        for (size_t i = 0; i < atoms.size(); ++i)
        {
            const auto& a = atoms[i];
            if (a.isHydrogen != drawHydrogen)
                continue;
            if (a.spawnAnim < 0.02f)
                continue;

            const auto& info = elementInfo (a.element);
            const auto colour = juce::Colour (info.colour);

            const float scale = 0.55f + 0.45f * a.spawnAnim;
            const float alpha = a.spawnAnim;

            const bool isHovered = ((int) i == hoveredAtom);
            const float hoverBoost = isHovered ? hoverAnim : 0.0f;
            const float audioBreath = 1.0f + audioPulse * (a.isHydrogen ? 0.035f : 0.065f);

            const float baseR = info.radius * drawScale() * scale;
            const float r = info.radius * s * scale * (1.0f + hoverBoost * 0.10f) * audioBreath;
            const auto centre = modelToVisualScreen (a.pos);
            const auto rect = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre);

            if (hoverBoost > 0.01f)
            {
                g.setColour (colour.withAlpha (0.14f * hoverBoost));
                g.fillEllipse (rect.expanded ((6.0f + hoverBoost * 3.0f) * uiScale));
            }

            const float fillAlpha = (a.isHydrogen ? 0.42f : 0.88f) * alpha;
            g.setColour (colour.withAlpha (fillAlpha));
            g.fillEllipse (rect);

            g.setColour (colour.withAlpha ((a.isHydrogen ? 0.35f : 0.65f) * alpha));
            g.drawEllipse (rect, 1.0f * uiScale);

            // Only label atoms that are large enough to read (check baseR independent of audio breathing
            // so hydrogen 'H' labels never flicker across the threshold during playback).
            if (baseR > 6.0f)
            {
                const float fontSize = a.isHydrogen ? r * 1.05f : r * 1.0f;
                g.setColour (juce::Colours::white.withAlpha ((a.isHydrogen ? 0.85f : 0.95f) * alpha));
                g.setFont (juce::Font (juce::FontOptions (fontSize).withStyle ("Bold")));
                g.drawText (info.symbol, rect, juce::Justification::centred, false);
            }
        }
    }
}

void MoleculeCanvas::paintEmptyHint (juce::Graphics& g) const
{
    const auto area = getLocalBounds().toFloat();
    const auto& info = elementInfo (currentElement);

    g.setColour (kHintText);
    g.setFont (juce::Font (juce::FontOptions (13.5f * uiScale)));
    g.drawText (isHalogen (currentElement) ? juce::String ("Build a carbon skeleton first")
                                         : juce::String ("Click anywhere to place ") + info.symbol,
                area.withHeight (24.0f * uiScale)
                    .withCentre ({ area.getCentreX(), area.getCentreY() - 6.0f * uiScale }),
                juce::Justification::centred, false);

    g.setColour (kHintText.withAlpha (0.65f));
    g.setFont (juce::Font (juce::FontOptions (11.5f * uiScale)));
    g.drawText ("Hydrogens fill in automatically  -  right click removes an atom",
                area.withHeight (20.0f * uiScale)
                    .withCentre ({ area.getCentreX(), area.getCentreY() + 16.0f * uiScale }),
                juce::Justification::centred, false);
}

// ---------------------------------------------------------------------------
//  Structural formula overlay  (problem 6)
// ---------------------------------------------------------------------------

void MoleculeCanvas::paintStructuralFormula (juce::Graphics& g) const
{
    if (molecule.heavyAtomCount() == 0)
        return;

    const auto text = molecule.structuralFormula();
    const auto name = molecule.commonName();
    const auto area = getLocalBounds().toFloat();

    const float pad = 6.0f * uiScale;   // 分子名/分子式贴近画布底边（下方 tab 栏无分隔线）
    const float labelSize = 9.5f * uiScale;
    const float valueSize = 14.0f * uiScale;
    const float nameSize = 16.0f * uiScale;

    // Small caption above the formula, kept very light so it never competes
    // with the molecule itself.
    g.setColour (kFormulaText.withAlpha (0.5f));
    g.setFont (juce::Font (juce::FontOptions (labelSize)));
    g.drawText ("STRUCTURE",
                juce::Rectangle<float> (pad,
                                        area.getBottom() - pad - valueSize - labelSize - 4.0f * uiScale,
                                        area.getWidth() * 0.8f,
                                        labelSize + 2.0f * uiScale),
                juce::Justification::bottomLeft, false);

    g.setColour (kFormulaText);
    g.setFont (juce::Font (juce::FontOptions (valueSize)));
    g.drawText (text,
                juce::Rectangle<float> (pad,
                                        area.getBottom() - pad - valueSize,
                                        area.getWidth() - pad * 2.0f,
                                        valueSize + 2.0f * uiScale),
                juce::Justification::bottomLeft, false);

    // Common name above the structure when the molecule is recognised.
    if (name.isNotEmpty())
    {
        const float nameBottom = area.getBottom() - pad - valueSize - labelSize - 10.0f * uiScale;

        g.setColour (kFormulaText.withAlpha (0.5f));
        g.setFont (juce::Font (juce::FontOptions (labelSize)));
        g.drawText ("COMMON NAME",
                    juce::Rectangle<float> (pad,
                                            nameBottom - nameSize - labelSize - 2.0f * uiScale,
                                            area.getWidth() * 0.8f,
                                            labelSize + 2.0f * uiScale),
                    juce::Justification::bottomLeft, false);

        g.setColour (juce::Colour (0xFF2A2A28));
        g.setFont (juce::Font (juce::FontOptions (nameSize).withStyle ("Bold")));
        g.drawText (name,
                    juce::Rectangle<float> (pad,
                                            nameBottom - nameSize,
                                            area.getWidth() - pad * 2.0f,
                                            nameSize + 2.0f * uiScale),
                    juce::Justification::bottomLeft, false);
    }
}

// ---------------------------------------------------------------------------
//  Drag ghost  (drag-to-place / drag-to-connect preview)
// ---------------------------------------------------------------------------

void MoleculeCanvas::paintGhost (juce::Graphics& g) const
{
    if (! dragActive)
        return;

    const auto& info = elementInfo (currentElement);
    const float s = drawScale();

    const auto centre = modelToScreen (dragGhostModel);
    const float r = info.radius * s;

    // Grey the ghost out when the release position is not placeable / bondable.
    const juce::Colour base = dragValid ? juce::Colour (info.colour)
                                        : juce::Colour (0xFFB0B0B0);

    // Preview the bond that will form when dragging outwards from an atom.
    const int source = dragTargetAtom >= 0 ? dragSourceAtom : dragAttachAtom;
    if (source >= 0 && source < (int) molecule.atoms().size())
    {
        const auto src = modelToScreen (molecule.atoms()[(size_t) source].pos);
        g.setColour (base.withAlpha (0.45f));
        g.drawLine (src.x, src.y, centre.x, centre.y, 1.4f * uiScale);
    }

    // Highlight the bondable target atom sitting under the pointer.
    if (dragTargetAtom >= 0 && dragValid)
    {
        const auto tp = modelToScreen (molecule.atoms()[(size_t) dragTargetAtom].pos);
        const float tr = elementInfo (molecule.atoms()[(size_t) dragTargetAtom].element).radius * s;

        g.setColour (juce::Colour (0xFF2A6FB0).withAlpha (0.25f));
        g.fillEllipse (juce::Rectangle<float> (tr * 2.0f + 8.0f * uiScale,
                                               tr * 2.0f + 8.0f * uiScale).withCentre (tp));
    }

    // The ghost atom itself.
    g.setColour (base.withAlpha (0.45f));
    g.fillEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre));

    g.setColour (base.withAlpha (0.85f));
    g.drawEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre),
                   1.2f * uiScale);

    if (r > 6.0f)
    {
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.setFont (juce::Font (juce::FontOptions (r).withStyle ("Bold")));
        g.drawText (info.symbol,
                    juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre),
                    juce::Justification::centred, false);
    }
}

// ---------------------------------------------------------------------------
//  Interaction
// ---------------------------------------------------------------------------

void MoleculeCanvas::mouseDown (const juce::MouseEvent& e)
{
    if (onPointerDown != nullptr)
        onPointerDown();
    if (dragActive && e.mods.isRightButtonDown())
    {
        cancelDrag();
        return;
    }
    cancelDrag();
    if (isShowing())
        grabKeyboardFocus();

    const auto screenPos = e.position;
    const auto modelPos = screenToModel (screenPos);
    const float s = drawScale();

    const int atomHit = molecule.hitTestAtom (modelPos, 1.0f);

    // --- Right click: break a bond, or remove a heavy atom ---
    if (e.mods.isRightButtonDown())
    {
        bool changed = false;

        if (atomHit >= 0)
        {
            changed = molecule.removeAtom (atomHit);
        }
        else
        {
            // Tolerance is expressed in model space, so widen it when zoomed out.
            const float tol = (s > 0.0001f) ? (8.0f * uiScale / s) : 8.0f;
            const int bondHit = molecule.hitTestBond (modelPos, tol);
            changed = (bondHit >= 0) && molecule.removeBond (bondHit);
        }

        if (changed)
        {
            hoveredAtom = -1;
            hoveredBond = -1;

            if (onMoleculeChanged != nullptr)
                onMoleculeChanged();
            repaint();
        }
        return;
    }

    if (! e.mods.isLeftButtonDown())
        return;

    // --- Left click on a bond: cycle its order ---
    if (atomHit < 0 && ! isHalogen (currentElement))
    {
        // Tolerance is expressed in model space, so widen it when zoomed out.
        const float tol = (s > 0.0001f) ? (8.0f * uiScale / s) : 8.0f;
        const int bondHit = molecule.hitTestBond (modelPos, tol);

        if (bondHit >= 0)
        {
            if (molecule.cycleBondOrder (bondHit))
            {
                if (onMoleculeChanged != nullptr)
                    onMoleculeChanged();
                repaint();
            }
            return;
        }
    }

    // --- Left press on empty space or a heavy atom: begin a drag ---
    // The ghost follows the pointer; the atom / bond is committed on mouse-up.
    const bool hitHeavy = atomHit >= 0 && ! molecule.atoms()[(size_t) atomHit].isHydrogen;

    dragActive       = true;
    dragSourceAtom   = hitHeavy ? atomHit : -1;
    if (isHalogen (currentElement) && atomHit >= 0 && molecule.atoms()[(size_t) atomHit].isHydrogen)
        dragSourceAtom = molecule.atoms()[(size_t) atomHit].parentIndex;
    dragTargetAtom   = -1;
    dragCurrentModel = modelPos;
    dragCurrentScreen = e.position;

    hoveredAtom = -1;
    hoveredBond = -1;

    updateDragValidity();

    setMouseCursor (juce::MouseCursor::CrosshairCursor);
    repaint();
}

void MoleculeCanvas::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragActive)
        return;

    dragCurrentScreen = e.position;
    dragCurrentModel = screenToModel (e.position);
    updateDragValidity();
    repaint();
}

void MoleculeCanvas::mouseUp (const juce::MouseEvent& e)
{
    if (! dragActive)
        return;

    dragCurrentScreen = e.position;
    dragCurrentModel = screenToModel (e.position);
    updateDragValidity();
    bool changed = false;
    if (dragValid && ! e.mods.isRightButtonDown())
    {
        changed = dragTargetAtom >= 0
            ? molecule.connectAtoms (dragSourceAtom, dragTargetAtom)
            : molecule.addAtom (currentElement, dragCurrentModel, dragAttachAtom) >= 0;
    }
    cancelDrag();

    if (changed)
    {
        ripplePos  = e.position;
        rippleAnim = 0.0f;
    }

    dragSourceAtom = -1;
    dragTargetAtom = -1;

    if (changed && onMoleculeChanged != nullptr)
        onMoleculeChanged();

    repaint();
}

void MoleculeCanvas::updateDragValidity()
{
    dragTargetAtom = dragAttachAtom = -1;
    dragValid = false;
    dragGhostModel = dragCurrentModel;
    if (! getLocalBounds().toFloat().contains (dragCurrentScreen))
        return;

    int atomHit = molecule.hitTestAtom (dragCurrentModel, 1.0f);
    if (isHalogen (currentElement))
    {
        if (atomHit >= 0 && molecule.atoms()[(size_t) atomHit].isHydrogen)
            atomHit = molecule.atoms()[(size_t) atomHit].parentIndex;
        dragAttachAtom = dragSourceAtom >= 0 ? dragSourceAtom
            : (atomHit >= 0 ? atomHit : molecule.attachmentIndex (currentElement, dragCurrentModel));
        dragValid = molecule.canAttach (currentElement, dragAttachAtom);
    }
    else if (dragSourceAtom >= 0 && atomHit >= 0 && ! molecule.atoms()[(size_t) atomHit].isHydrogen
             && atomHit != dragSourceAtom)
    {
        dragTargetAtom = atomHit;
        dragValid = molecule.canConnect (dragSourceAtom, atomHit);
    }
    else
    {
        dragAttachAtom = dragSourceAtom >= 0 ? dragSourceAtom : molecule.attachmentIndex (currentElement, dragCurrentModel);
        dragValid = molecule.heavyAtomCount() == 0 || molecule.canAttach (currentElement, dragAttachAtom);
    }
    if (dragValid && dragAttachAtom >= 0)
        dragGhostModel = molecule.placementPosition (dragAttachAtom, dragCurrentModel);
}

void MoleculeCanvas::cancelDrag()
{
    dragActive = dragValid = false;
    dragSourceAtom = dragTargetAtom = dragAttachAtom = -1;
    hoveredAtom = hoveredBond = -1;
    setMouseCursor (juce::MouseCursor::NormalCursor);
    repaint();
}

bool MoleculeCanvas::keyPressed (const juce::KeyPress& key)
{
    if (key != juce::KeyPress::escapeKey || ! dragActive)
        return false;
    cancelDrag();
    return true;
}

void MoleculeCanvas::mouseMove (const juce::MouseEvent& e)
{
    if (dragActive)
        return;

    const auto modelPos = screenToModel (e.position);
    const float s = drawScale();

    const int atomHit = molecule.hitTestAtom (modelPos, 1.0f);
    int bondHit = -1;

    if (atomHit < 0)
    {
        const float tol = (s > 0.0001f) ? (8.0f * uiScale / s) : 8.0f;
        bondHit = molecule.hitTestBond (modelPos, tol);
    }

    if (atomHit != hoveredAtom || bondHit != hoveredBond)
    {
        hoveredAtom = atomHit;
        hoveredBond = bondHit;
        hoverAnim = 0.0f;

        const bool atomInteractive = atomHit >= 0
                                     && ! molecule.atoms()[(size_t) atomHit].isHydrogen;
        const bool bondInteractive = bondHit >= 0
                                     && molecule.maxOrderForBond (bondHit) > 1;

        setMouseCursor ((atomInteractive || bondInteractive)
                            ? juce::MouseCursor::PointingHandCursor
                            : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void MoleculeCanvas::mouseExit (const juce::MouseEvent&)
{
    if (hoveredAtom >= 0 || hoveredBond >= 0)
    {
        hoveredAtom = -1;
        hoveredBond = -1;
        setMouseCursor (juce::MouseCursor::NormalCursor);
        repaint();
    }
}

// ---------------------------------------------------------------------------
//  Hover tooltips (v1.1.3)
// ---------------------------------------------------------------------------

juce::String MoleculeCanvas::getTooltip()
{
    if (hoveredAtom >= 0 && hoveredAtom < (int) molecule.atoms().size())
    {
        const auto& atom = molecule.atoms()[(size_t) hoveredAtom];
        const auto& info = elementInfo (atom.element);
        if (isHalogen (atom.element))
        {
            constexpr const char* effects[] { "Comb", "Ring modulation", "Saturation", "Chorus" };
            return juce::String (info.name) + " - " + effects[(int) atom.element - (int) Element::Fluorine]
                + ". Right-click to remove.";
        }
        if (isHalogen (currentElement))
        {
            const int target = atom.isHydrogen ? atom.parentIndex : hoveredAtom;
            return molecule.canAttach (currentElement, target)
                ? juce::String ("Replace a carbon-bound hydrogen with ") + elementInfo (currentElement).symbol
                : juce::String ("Requires a carbon with a replaceable hydrogen");
        }
        if (atom.isHydrogen)
            return info.name;
        return juce::String (info.name) + " - drag to grow or bond";
    }

    if (hoveredBond >= 0 && molecule.maxOrderForBond (hoveredBond) > 1)
        return "Click to cycle bond order";

    return {};
}

void MoleculeCanvas::clearMolecule()
{
    cancelDrag();
    molecule.clear();
    hoveredAtom = -1;
    hoveredBond = -1;
    viewScale = 1.0f;
    viewScaleTarget = 1.0f;
    modelCentre = { 0.0f, 0.0f };

    if (onMoleculeChanged != nullptr)
        onMoleculeChanged();
    repaint();
}

void MoleculeCanvas::restoreMolecule (const juce::ValueTree& tree, bool notify)
{
    cancelDrag();
    if (! molecule.fromValueTree (tree))
        return;

    hoveredAtom = -1;
    hoveredBond = -1;
    viewScale = 1.0f;
    viewScaleTarget = 1.0f;
    modelCentre = { 0.0f, 0.0f };

    if (notify && onMoleculeChanged != nullptr)
        onMoleculeChanged();
    repaint();
}

// ---------------------------------------------------------------------------
//  Animation
// ---------------------------------------------------------------------------

void MoleculeCanvas::advanceAnimation (float dt)
{
    bool needsRepaint = true;

    fxAnimTime += dt / 60.0f;
    if (fxAnimTime > 10000.0f)
        fxAnimTime -= 10000.0f;

    const float desiredPulse = molecule.atoms().empty()
        ? 0.0f
        : juce::jlimit (0.0f, 1.0f, targetAudioLevel * 1.65f);
    const float slew = (desiredPulse > audioPulse) ? 0.36f : 0.11f;
    audioPulse += (desiredPulse - audioPulse) * juce::jlimit (0.0f, 1.0f, dt * slew);
    if (audioPulse < 0.0005f && desiredPulse == 0.0f)
        audioPulse = 0.0f;

    if (! molecule.atoms().empty())
    {
        // Relaxation runs in model space and gently re-centres towards the
        // origin, independent of the view transform.
        if (! dragActive)
            molecule.relaxStep (dt);
        molecule.advanceAnimations (dt);
    }

    if (! dragActive)
        updateViewScale (dt);

    if (hoveredAtom >= 0 || hoveredBond >= 0)
    {
        if (hoverAnim < 1.0f)
        {
            hoverAnim = juce::jmin (1.0f, hoverAnim + dt * 0.18f);
            needsRepaint = true;
        }
    }

    if (rippleAnim < 1.0f)
    {
        rippleAnim = juce::jmin (1.0f, rippleAnim + dt * 0.05f);
        needsRepaint = true;
    }

    if (needsRepaint)
        repaint();
}

} // namespace organic
