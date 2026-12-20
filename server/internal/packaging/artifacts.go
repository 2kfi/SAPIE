package packaging

import (
	"fmt"
	"os"
	"path/filepath"
	"regexp"
	"strings"
)

var artifactIDPattern=regexp.MustCompile(`^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$`)

func BuildBase(directory string, maxPartSize int64) error {
	project,err:=loadProject(directory);if err!=nil{return err}
	sourceRoot:=filepath.Join(directory,"source")
	files,err:=listRegularFiles(sourceRoot);if err!=nil{return err}
	groups,err:=splitFiles(sourceRoot,files,maxPartSize);if err!=nil{return err}
	kept:=make([]Artifact,0,len(project.Artifacts)+len(groups))
	for _,old:=range project.Artifacts {
		if old.Kind=="base_package" {
			_ = os.Remove(filepath.Join(directory,"artifacts",old.File))
			_ = os.Remove(filepath.Join(directory,filepath.FromSlash(old.Install.WriteManifest)))
			continue
		}
		kept=append(kept,old)
	}
	project.Artifacts=kept
	install:=Install{Method:"extract",Destination:&Destination{Root:"game",Path:"."},DependsOn:map[string]any{"all":[]any{}},WriteManifest:""}
	for index,group:=range groups {
		sequence:=index+1
		id:=fmt.Sprintf("base-%03d",sequence)
		file:=fmt.Sprintf("game-package-%03d.tar.gz",sequence)
		item,err:=writeArtifact(sourceRoot,directory,id,"artifacts/"+file,"base_package",true,group,install,100,maxPartSize)
		if err!=nil{return fmt.Errorf("build %s: %w",id,err)}
		item.File=file
		project.Artifacts=append(project.Artifacts,item)
	}
	if err:=saveProject(directory,project);err!=nil{return err}
	return nil
}

func AddExtraArtifact(directory,kind,id,source,destination string,steps []string,requires []string,overwrite bool) error {
	if kind!="addon"&&kind!="patch"{return fmt.Errorf("artifact kind must be addon or patch")}
	if !artifactIDPattern.MatchString(id){return fmt.Errorf("artifact ID %q must use letters, digits, dot, underscore or hyphen",id)}
	project,err:=loadProject(directory);if err!=nil{return err}
	for _,existing:=range project.Artifacts{if existing.ID==id{return fmt.Errorf("artifact ID %q already exists",id)}}
	workSource:=filepath.Join(directory,".import-"+id)
	_ = os.RemoveAll(workSource)
	if err:=importSource(source,workSource);err!=nil{return fmt.Errorf("import %s source: %w",kind,err)}
	defer os.RemoveAll(workSource)
	files,err:=listRegularFiles(workSource);if err!=nil{return err}
	install:=Install{DependsOn:map[string]any{"all":[]any{}},Overwrite:overwrite}
	if len(steps)>0 {
		install.Method="steps"
		for index,stepValue:=range steps {
			sourcePath,destinationPath,ok:=strings.Cut(stepValue,"=")
			if !ok{return fmt.Errorf("--step %d must use archive-source=destination",index+1)}
			sourcePath,err=cleanDestination(strings.TrimSpace(sourcePath));if err!=nil{return fmt.Errorf("--step %d source: %w",index+1,err)}
			destinationPath,err=cleanDestination(strings.TrimSpace(destinationPath));if err!=nil{return fmt.Errorf("--step %d destination: %w",index+1,err)}
			install.Steps=append(install.Steps,InstallStep{Method:"extract",Source:sourcePath,Destination:Destination{Root:"game",Path:destinationPath}})
		}
	} else {
		install.Method="extract"
		destination,err=cleanDestination(destination);if err!=nil{return fmt.Errorf("destination: %w",err)}
		install.Destination=&Destination{Root:"game",Path:destination}
	}
	conditions,err:=parseRequirements(project.GameID,requires);if err!=nil{return err}
	install.DependsOn=map[string]any{"all":conditions}
	priority:=80
	file:="game-addon-"+strings.TrimPrefix(id,"addon-")+".tar.gz"
	if kind=="patch"{priority=70;file="patch-"+strings.TrimPrefix(id,"patch-")+".tar.gz"}
	item,err:=writeArtifact(workSource,directory,id,"artifacts/"+file,kind,false,files,install,priority,0)
	if err!=nil{return err}
	item.File=file
	project.Artifacts=append(project.Artifacts,item)
	return saveProject(directory,project)
}

func parseRequirements(gameID string,values []string)([]any,error){
	conditions:=make([]any,0,len(values))
	for _,value:=range values{
		switch{
		case value=="game:installed":
			conditions=append(conditions,map[string]any{"type":"game","game_id":gameID,"status":"installed"})
		case strings.HasPrefix(value,"artifact:"):
			parts:=strings.Split(value,":")
			if len(parts)!=3||parts[2]!="installed"||!artifactIDPattern.MatchString(parts[1]){return nil,fmt.Errorf("invalid dependency %q; use artifact:ID:installed",value)}
			conditions=append(conditions,map[string]any{"type":"artifact","artifact_id":parts[1],"status":"installed"})
		default:
			return nil,fmt.Errorf("invalid dependency %q; use game:installed or artifact:ID:installed",value)
		}
	}
	return conditions,nil
}
