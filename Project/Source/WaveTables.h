#pragma once
#include "CaymanFilters.h"
#include <iterator>
// The wavetable layer beside the strings: its controls and its tables.
namespace live {
enum WaveControl {WvOn,WvA,WvB,
 WvGain,WvMorph,WvFall,WvOctave,
 WvAttack,WvDecay,WvSustain,WvRelease,
 WvFilter,WvCutoff,WvPeak,WvAmount,
 WvFAttack,WvFDecay,WvFSustain,WvFRelease,wvCount};
// A table is a list of partials, all in sine phase, so that any two of them can be
// mixed without one cancelling the other. "quarter" is four times the ratio to the
// note, because the overtones of a bell lie between the harmonics. The amplitudes
// give every table the same loudness (A-weighted, at 220 Hz).
struct Partial{short quarter;float amp;};
struct WaveTable{const char* name;const char* group;const Partial* parts;int count;
 // Whether one period of the note is not enough to show the whole shape.
 constexpr bool bell()const{for(int i=0;i<count;i++)if(parts[i].quarter%4)return true;return false;}
};
// From the Adventure Kid Waveforms (AKWF) by Kristoffer Ekstrand, public domain (CC0):
// their overtones, measured from the 600 samples of each. The others are our own.
inline constexpr Partial waveSine[]={
 {4,1.18f}};
inline constexpr Partial waveTriangle[]={
 {4,1.12f},{12,.124f},{20,.0448f},{28,.0229f},{36,.0138f},{44,.00926f},{52,.00663f},{60,.00498f},{68,.00388f},
 {76,.00311f},{84,.00254f},{92,.00212f},{100,.00179f},{108,.00154f},{116,.00133f},{124,.00117f},{132,.00103f},
 {140,.000915f},{148,.000819f},{156,.000737f},{164,.000667f},{172,.000606f},{180,.000553f},{188,.000507f},
 {196,.000467f},{204,.000431f},{212,.000399f},{220,.000371f},{228,.000345f},{236,.000322f},{244,.000301f},
 {252,.000282f},{260,.000265f},{268,.00025f},{276,.000235f},{284,.000222f},{292,.00021f},{300,.000199f},{308,.000189f},
 {316,.00018f},{324,.000171f},{332,.000163f},{340,.000155f},{348,.000148f},{356,.000141f},{364,.000135f},{372,.00013f},
 {380,.000124f},{388,.000119f},{396,.000114f}};
inline constexpr Partial waveSaw[]={
 {4,.499f},{8,.25f},{12,.166f},{16,.125f},{20,.0998f},{24,.0832f},{28,.0713f},{32,.0624f},{36,.0555f},{40,.0499f},
 {44,.0454f},{48,.0416f},{52,.0384f},{56,.0357f},{60,.0333f},{64,.0312f},{68,.0294f},{72,.0277f},{76,.0263f},{80,.025f},
 {84,.0238f},{88,.0227f},{92,.0217f},{96,.0208f},{100,.02f},{104,.0192f},{108,.0185f},{112,.0178f},{116,.0172f},
 {120,.0166f},{124,.0161f},{128,.0156f},{132,.0151f},{136,.0147f},{140,.0143f},{144,.0139f},{148,.0135f},{152,.0131f},
 {156,.0128f},{160,.0125f},{164,.0122f},{168,.0119f},{172,.0116f},{176,.0114f},{180,.0111f},{184,.0109f},{188,.0106f},
 {192,.0104f},{196,.0102f},{200,.00999f},{204,.00979f},{208,.0096f},{212,.00942f},{216,.00925f},{220,.00908f},
 {224,.00892f},{228,.00876f},{232,.00861f},{236,.00846f},{240,.00832f},{244,.00818f},{248,.00805f},{252,.00792f},
 {256,.0078f},{260,.00768f},{264,.00756f},{268,.00745f},{272,.00734f},{276,.00724f},{280,.00713f},{284,.00703f},
 {288,.00693f},{292,.00684f},{296,.00675f},{300,.00666f},{304,.00657f},{308,.00648f},{312,.0064f},{316,.00632f},
 {320,.00624f},{324,.00616f},{328,.00609f},{332,.00602f},{336,.00594f},{340,.00587f},{344,.00581f},{348,.00574f},
 {352,.00567f},{356,.00561f},{360,.00555f},{364,.00549f},{368,.00543f},{372,.00537f},{376,.00531f},{380,.00526f},
 {384,.0052f},{388,.00515f},{392,.00509f},{396,.00504f},{400,.00499f},{404,.00494f},{408,.0049f},{412,.00485f},
 {416,.0048f},{420,.00475f},{424,.00471f},{428,.00467f},{432,.00462f},{436,.00458f},{440,.00454f},{444,.0045f},
 {448,.00446f},{452,.00442f},{456,.00438f},{460,.00434f},{464,.0043f},{468,.00427f},{472,.00423f},{476,.0042f},
 {480,.00416f},{484,.00413f},{488,.00409f},{492,.00406f},{496,.00403f},{500,.00399f},{504,.00396f},{508,.00393f},
 {512,.0039f},{516,.00387f},{520,.00384f},{524,.00381f},{528,.00378f},{532,.00375f},{536,.00373f},{540,.0037f},
 {544,.00367f},{548,.00364f},{552,.00362f},{556,.00359f},{560,.00357f},{564,.00354f},{568,.00352f},{572,.00349f},
 {576,.00347f},{580,.00344f},{584,.00342f},{588,.0034f},{592,.00337f},{596,.00335f},{600,.00333f},{604,.00331f},
 {608,.00329f},{612,.00326f},{616,.00324f},{620,.00322f},{624,.0032f},{628,.00318f},{632,.00316f},{636,.00314f},
 {640,.00312f}};
inline constexpr Partial waveSquare[]={
 {4,.678f},{12,.226f},{20,.136f},{28,.0969f},{36,.0753f},{44,.0616f},{52,.0522f},{60,.0452f},{68,.0399f},{76,.0357f},
 {84,.0323f},{92,.0295f},{100,.0271f},{108,.0251f},{116,.0234f},{124,.0219f},{132,.0205f},{140,.0194f},{148,.0183f},
 {156,.0174f},{164,.0165f},{172,.0158f},{180,.0151f},{188,.0144f},{196,.0138f},{204,.0133f},{212,.0128f},{220,.0123f},
 {228,.0119f},{236,.0115f},{244,.0111f},{252,.0108f},{260,.0104f},{268,.0101f},{276,.00983f},{284,.00955f},
 {292,.00929f},{300,.00904f},{308,.00881f},{316,.00858f},{324,.00837f},{332,.00817f},{340,.00798f},{348,.00779f},
 {356,.00762f},{364,.00745f},{372,.00729f},{380,.00714f},{388,.00699f},{396,.00685f},{404,.00671f},{412,.00658f},
 {420,.00646f},{428,.00634f},{436,.00622f},{444,.00611f},{452,.006f},{460,.0059f},{468,.00579f},{476,.0057f},
 {484,.0056f},{492,.00551f},{500,.00542f},{508,.00534f},{516,.00526f},{524,.00518f},{532,.0051f},{540,.00502f},
 {548,.00495f},{556,.00488f},{564,.00481f},{572,.00474f},{580,.00468f},{588,.00461f},{596,.00455f},{604,.00449f},
 {612,.00443f},{620,.00437f},{628,.00432f},{636,.00426f}};
inline constexpr Partial waveAcousticsoft[]={ // aguitar_0036
 {4,.77f},{8,.392f},{12,.148f},{16,.062f},{20,.0203f},{24,.00462f},{28,.00996f},{32,.0186f},{36,.0336f},{40,.0243f},
 {44,.0107f},{52,.00859f},{56,.00465f},{60,.00539f},{64,.00376f}};
inline constexpr Partial waveAcousticwarm[]={ // aguitar_0010
 {4,.35f},{8,.22f},{12,.383f},{16,.0743f},{20,.0487f},{24,.0168f},{28,.0439f},{32,.0214f},{36,.00675f},{40,.0149f},
 {44,.00165f},{52,.015f}};
inline constexpr Partial waveAcousticbright[]={ // aguitar_0020
 {4,.43f},{8,.427f},{12,.0558f},{16,.078f},{20,.0943f},{24,.113f},{28,.108f},{32,.00362f},{36,.0542f},{40,.011f},
 {44,.00902f},{48,.0082f},{52,.0212f},{56,.0123f},{60,.0101f},{64,.0244f},{68,.00891f},{72,.00452f},{76,.00335f},
 {84,.00153f},{88,.00268f},{92,.00435f},{96,.00445f},{104,.0015f},{108,.00146f}};
inline constexpr Partial waveClavmedium[]={ // clavinet_0013
 {4,.26f},{8,.411f},{12,.132f},{16,.119f},{20,.0878f},{24,.0107f},{28,.0232f},{32,.0342f},{36,.0697f},{40,.0644f},
 {44,.115f},{48,.0508f},{52,.0266f},{56,.00556f},{60,.0107f},{64,.00303f},{68,.0162f},{72,.00998f}};
inline constexpr Partial waveEPmedium[]={ // epiano_0033
 {4,.375f},{8,.305f},{12,.167f},{16,.254f},{20,.0144f},{24,.0693f},{28,.0714f},{32,.0185f},{36,.0156f},{40,.0283f},
 {44,.0126f},{48,.00176f},{52,.00954f},{56,.0072f},{60,.00115f},{64,.00305f},{68,.00329f},{80,.00141f}};
inline constexpr Partial waveEguitarhollow[]={ // eguitar_0002
 {4,.784f},{8,.00579f},{12,.25f},{16,.00558f},{20,.137f},{24,.00527f},{28,.0858f},{32,.0049f},{36,.0562f},{40,.00445f},
 {44,.0371f},{48,.00396f},{52,.0244f},{56,.00337f},{60,.0163f},{64,.00274f},{68,.012f},{76,.0101f},{84,.0092f},
 {92,.00835f},{100,.00726f},{108,.00593f},{116,.00455f},{124,.00336f},{132,.00267f},{140,.00252f},{148,.00261f},
 {156,.00266f},{164,.00254f}};
inline constexpr Partial waveEguitarrich[]={ // eguitar_0021
 {4,.33f},{8,.083f},{12,.324f},{16,.126f},{20,.0369f},{24,.091f},{28,.0832f},{32,.096f},{36,.0508f},{40,.0101f},
 {44,.014f},{48,.0473f},{52,.015f},{56,.027f},{60,.00975f},{64,.0198f},{68,.00207f},{72,.0185f},{76,.0165f},{80,.0209f},
 {84,.0102f},{88,.00121f},{92,.0171f},{96,.0164f},{100,.0114f},{104,.00267f},{108,.0102f},{112,.00729f},{116,.00838f},
 {120,.00114f},{124,.0068f},{128,.00509f},{132,.00566f},{140,.00319f},{144,.00373f},{148,.0036f},{152,.0021f},
 {156,.00308f},{160,.00377f},{164,.00226f},{168,.00118f},{172,.00156f},{176,.00481f},{180,.00382f},{184,.00199f},
 {188,.00203f},{192,.00337f},{196,.003f},{200,.00305f},{212,.00198f},{216,.00185f},{220,.00111f},{224,.00121f},
 {228,.00126f},{244,.00152f}};
inline constexpr Partial waveCheezedark[]={ // cheeze_0003
 {4,1.01f},{8,.266f},{12,.102f},{16,.0479f},{20,.0234f},{24,.0131f},{28,.00679f},{32,.00428f}};
inline constexpr Partial waveCheezebright[]={ // cheeze_0006
 {4,.702f},{8,.288f},{12,.171f},{16,.117f},{20,.0867f},{24,.0675f},{28,.0545f},{32,.0449f},{36,.0378f},{40,.0322f},
 {44,.0278f},{48,.0242f},{52,.0212f},{56,.0187f},{60,.0166f},{64,.0148f},{68,.0133f},{72,.0119f},{76,.0107f},
 {80,.00972f},{84,.00881f},{88,.008f},{92,.00729f},{96,.00664f},{100,.00607f},{104,.00555f},{108,.00509f},{112,.00466f},
 {116,.00429f},{120,.00393f},{124,.00363f},{128,.00333f},{132,.00308f},{136,.00284f},{140,.00263f},{144,.00242f},
 {148,.00224f}};
inline constexpr Partial waveVoiceopen[]={ // hvoice_0091
 {4,.144f},{8,.233f},{12,.158f},{16,.166f},{20,.241f},{24,.1f},{28,.0283f},{32,.02f},{36,.0148f},{40,.0101f},
 {44,.00784f},{48,.00619f},{52,.00673f},{56,.00315f},{60,.00744f},{64,.00806f},{68,.0119f},{72,.0158f},{76,.0224f},
 {80,.0119f},{84,.00379f},{88,.004f},{92,.00579f},{96,.00241f},{100,.00216f},{104,.0036f},{108,.00263f},{112,.00203f},
 {116,.00269f},{120,.00284f},{124,.00275f},{128,.00368f},{132,.00314f},{136,.00602f},{140,.00668f},{144,.00983f},
 {148,.00867f},{152,.00474f},{156,.00358f},{160,.00152f},{164,.0016f},{184,.000789f},{188,.00118f},{196,.00171f},
 {204,.00125f},{208,.00107f},{212,.00185f},{216,.000995f},{220,.00132f},{224,.00139f},{228,.00102f},{232,.00138f},
 {236,.000926f},{240,.00131f},{244,.0012f},{248,.000799f},{580,.000736f},{584,.00103f},{588,.000838f}};
inline constexpr Partial waveFMBell1[]={ // fmsynth_0120
 {4,.601f},{8,.00533f},{18,.00444f},{22,.207f},{30,.207f},{34,.00452f},{48,.0344f},{56,.0344f},{74,.0038f},{82,.0038f}};
inline constexpr Partial waveKalimba1[]={ // fmsynth_0121
 {4,.632f},{8,.00618f},{20,.00425f},{24,.201f},{32,.201f},{36,.00413f},{52,.0309f},{60,.0311f},{80,.00328f},
 {88,.00306f}};
inline constexpr Partial waveKalimba2[]={ // fmsynth_0119
 {4,.565f},{8,.00406f},{16,.00466f},{20,.214f},{28,.214f},{32,.00506f},{40,.00225f},{44,.0389f},{52,.0385f},{68,.0044f},
 {76,.00472f}};
inline constexpr Partial waveChime[]={
 {4,.48f},{8,.106f},{11,.298f},{22,.202f},{36,.106f}};
inline constexpr Partial waveJawari[]={
 {4,.139f},{8,.0751f},{12,.0587f},{16,.057f},{20,.063f},{24,.0733f},{28,.0847f},{32,.0937f},{36,.0977f},{40,.0955f},
 {44,.0882f},{48,.0783f},{52,.0686f},{56,.0613f},{60,.0572f},{64,.056f},{68,.0565f},{72,.0574f},{76,.0578f},{80,.0571f},
 {84,.0551f},{88,.0519f},{92,.048f},{96,.0438f},{100,.0397f},{104,.0361f},{108,.0332f},{112,.031f},{116,.0295f},
 {120,.0286f},{124,.0279f},{128,.0274f},{132,.0268f},{136,.0261f},{140,.025f},{144,.0238f},{148,.0222f},{152,.0205f},
 {156,.0186f},{160,.0166f},{164,.0146f},{168,.0128f},{172,.011f},{176,.00942f},{180,.00803f},{184,.00683f},
 {188,.00584f},{192,.00502f}};
inline constexpr Partial waveFlageolet[]={
 {4,.893f},{8,.268f},{12,.0625f},{16,.143f},{24,.0447f},{32,.0804f},{48,.0268f}};
// The order is stored in sounds and projects: add new tables at the end only.
inline constexpr WaveTable waveTables[]={
 {"Sine","Common",waveSine,int(std::size(waveSine))},
 {"Triangle","Common",waveTriangle,int(std::size(waveTriangle))},
 {"Saw","Common",waveSaw,int(std::size(waveSaw))},
 {"Square","Common",waveSquare,int(std::size(waveSquare))},
 {"Acoustic soft","Strings",waveAcousticsoft,int(std::size(waveAcousticsoft))},
 {"Acoustic warm","Strings",waveAcousticwarm,int(std::size(waveAcousticwarm))},
 {"Acoustic bright","Strings",waveAcousticbright,int(std::size(waveAcousticbright))},
 {"Clav medium","Strings",waveClavmedium,int(std::size(waveClavmedium))},
 {"E-guitar hollow","Strings",waveEguitarhollow,int(std::size(waveEguitarhollow))},
 {"E-guitar rich","Strings",waveEguitarrich,int(std::size(waveEguitarrich))},
 {"EP medium","Keys and voice",waveEPmedium,int(std::size(waveEPmedium))},
 {"Cheeze dark","Keys and voice",waveCheezedark,int(std::size(waveCheezedark))},
 {"Cheeze bright","Keys and voice",waveCheezebright,int(std::size(waveCheezebright))},
 {"Voice open","Keys and voice",waveVoiceopen,int(std::size(waveVoiceopen))},
 {"FM Bell 1","Bells",waveFMBell1,int(std::size(waveFMBell1))},
 {"Kalimba 1","Bells",waveKalimba1,int(std::size(waveKalimba1))},
 {"Kalimba 2","Bells",waveKalimba2,int(std::size(waveKalimba2))},
 {"Chime","Bells",waveChime,int(std::size(waveChime))},
 {"Jawari","Plucked colours",waveJawari,int(std::size(waveJawari))},
 {"Flageolet","Plucked colours",waveFlageolet,int(std::size(waveFlageolet))}
};
inline constexpr int tableCount=int(std::size(waveTables));
inline constexpr int layerMin(int i){return i==WvOctave?-2:i==WvAmount?-100:0;}
inline constexpr int layerMax(int i){return i==WvOn?1:i==WvA||i==WvB?tableCount-1:i==WvOctave?2:i==WvFilter?caymanflt::numTypes:100;}
// Off, and set as a bell: Chime falls to Sine within a third of a second.
inline constexpr int layerDefault(int i){
 constexpr int v[wvCount]={0,17,0, 50,100,62,0, 8,82,0,75, 0,70,20,0, 0,60,0,60};
 return v[i];
}
// The gain in decibels: 0 in the middle of the knob, +12 at its end, silence at 0.
inline double layerGain(double v){return 40*std::log10(std::max(v,.001)/50);}
// Times in milliseconds. 0 leaves the morph where its knob is.
inline double layerTime(int i,double v){return i==WvFall?(v<=0?0:10*std::pow(300.,.01*v)):i==WvAttack||i==WvFAttack?std::pow(5000.,.01*v):10*std::pow(1000.,.01*v);}
}
