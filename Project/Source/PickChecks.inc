  {
   auto& pp=l.s.picks[l.s.guitar];auto& bank=pp.current();CHECK(bank[CSource]==Original);
   gesture(1250,292,-24);CHECK(bank[CGain]==contactDefault[CGain]+12);gesture(1250,292,0,2);CHECK(bank[CGain]==contactDefault[CGain]);
   gesture(795,645);CHECK(bank[CMaterial]==2);gesture(939,567);CHECK(bank[CMaterial]==0);
   gesture(1638,211);CHECK(pp.side==1&&pp.current()[CSource]==Mixed);gesture(1390,292,-18);CHECK(pp.current()[CBlend]!=bank[CBlend]);
   gesture(1800,211);gesture(1579,211);gesture(1710,211);CHECK(pp.current()[CSource]==Original);gesture(1800,211);gesture(1579,211);CHECK(!pp.custom());
   gesture(1550,665);CHECK(l.s.knob[4]==52);gesture(1550,665,0,2);CHECK(l.s.knob[4]==initKnob[4]);
   gesture(641,982);CHECK(bank[CTime]==40);
   gesture(1810,798);gesture(1376,1020);CHECK(l.contactPreview.exchange(-1)==((l.s.guitar<<8)|128|64|16|1));
   gesture(1383,1020,0,2);CHECK(bank[CLocked]==2);
   gesture(1160,800);CHECK((l.contactPreview.exchange(-1)&127)==(64|48|1));
   gesture(1800,211);gesture(1690,800);gesture(1314,1020);l.contactPreview=-1;
   CHECK(all()==before&&l.view==Live::synthPage&&l.section==Live::pickingTab&&!pp.custom());
   // Reset is for the page it is on.
   bank.hand.choose(2);bank.value[CGain]=90;gesture(1800,211);CHECK(bank[CGain]==contactDefault[CGain]&&bank.hand[HImpact]==recipes[2][0]);
   bank.value[CGain]=90;section(Live::handTab);gesture(1800,211);CHECK(bank[CGain]==90&&!bank.hand.custom());section(Live::pickingTab);bank.resetContact();
   {// WAVs that were imported are not replaced before the question is answered.
    auto& other=pp.bank[1];other.slots[3].loaded=true;CHECK(other.imported()&&!bank.imported());bank.value[CGain]=90;
    gesture(1710,211);CHECK(pp.side==0&&other.imported()&&other[CGain]!=90);
    ModalComponentManager::getInstance()->cancelAllModalComponents();other.slots[3].loaded=false;
    gesture(1710,211);CHECK(pp.side==1&&other[CGain]==90);pp.reset();CHECK(!pp.custom());
   }
   if(argc>1){
    const int old=l.s.guitar;l.s.guitar=1;l.s.picks[1].side=1;
    auto im=ui->createComponentSnapshot(ui->getLocalBounds());
    FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Hybrid.png"));
    out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));
    l.s.picks[1].reset();l.s.guitar=old;
   }
  }
